#include "services/SubscriptionServices.h"
#include "data/Repositories.h"
#include "domain/Accounts.h"
#include "domain/Core.h"
#include "domain/Pricing.h"
#include "services/AccountServices.h"

#include <algorithm>
#include <QFile>
#include <QHash>

SubscriptionService::SubscriptionService(ISubscriptionRepository& subscriptions, IMemberRepository& members,
                                         IMembershipPlanRepository& plans, IServiceRepository& services,
                                         const PricingCalculator& calculator, const IDiscount& discount,
                                         AuditService& audit)
    : m_subscriptions(subscriptions)
    , m_members(members)
    , m_plans(plans)
    , m_services(services)
    , m_calculator(calculator)
    , m_discount(discount)
    , m_audit(audit)
{
}

PriceBreakdown SubscriptionService::checkAndPrice(int memberId, int planId, const DateRange& period,
                                                  const QList<int>& serviceIds, const QDate& today,
                                                  int excludeSubscriptionId) const
{
    auto member = m_members.findById(memberId);
    if (!member)
        throw NotFoundException(QStringLiteral("Narys nerastas."));

    if (period.start() < today)
        throw ValidationException(QStringLiteral("Narystės pradžia negali būti praeityje."));

    const QString problem = member->eligibilityProblem(period);
    if (!problem.isEmpty())
        throw BusinessRuleException(problem);

    auto plan = m_plans.findById(planId);
    if (!plan)
        throw NotFoundException(QStringLiteral("Narystės planas nerastas."));

    if (m_subscriptions.hasOverlappingActive(memberId, period, excludeSubscriptionId))
        throw BusinessRuleException(QStringLiteral(
            "Narys jau turi aktyvią narystę, kuri persidengia su laikotarpiu %1.").arg(period.toString()));

    QList<int> ids = serviceIds;
    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());

    return m_calculator.preliminary(*plan, period, m_services.findByIds(ids));
}

PriceBreakdown SubscriptionService::previewPrice(const UserAccount& actor, int memberId, int planId,
                                                 const DateRange& period, const QList<int>& serviceIds,
                                                 const QDate& today) const
{
    actor.requirePermission(Permission::ManageSubscriptions);
    return checkAndPrice(memberId, planId, period, serviceIds, today, 0);
}

int SubscriptionService::create(const UserAccount& actor, int memberId, int planId, const DateRange& period,
                                const QList<int>& serviceIds, const QDate& today)
{
    actor.requirePermission(Permission::ManageSubscriptions);
    const PriceBreakdown price = checkAndPrice(memberId, planId, period, serviceIds, today, 0);

    Subscription subscription(memberId, planId, actor.id(), period, price.total, price.lines);
    const int id = m_subscriptions.add(subscription);
    m_audit.record(&actor, QStringLiteral("CREATE_SUBSCRIPTION"), QStringLiteral("Subscription"), id,
                   QStringLiteral("Narys #%1, planas #%2, %3, %4")
                       .arg(memberId).arg(planId).arg(period.toString(), price.total.toString()));
    return id;
}

int SubscriptionService::extend(const UserAccount& actor, int subscriptionId, const QDate& newEnd,
                                const QDate& today)
{
    actor.requirePermission(Permission::ManageSubscriptions);
    auto old = load(subscriptionId);
    if (!old->isActive())
        throw BusinessRuleException(QStringLiteral("Pratęsti galima tik aktyvią narystę."));
    if (!newEnd.isValid() || newEnd <= old->period().end())
        throw ValidationException(QStringLiteral("Nauja pabaigos data turi būti vėlesnė nei %1.")
                                      .arg(old->period().end().toString(QStringLiteral("yyyy-MM-dd"))));
    if (old->period().end() < today)
        throw BusinessRuleException(QStringLiteral("Narystė jau pasibaigė. Užbaikite ją ir sudarykite naują."));

    QList<int> serviceIds;
    for (const auto& line : old->services())
        serviceIds << line.serviceId;

    const int newId = create(actor, old->memberId(), old->planId(), DateRange(old->period().end(), newEnd),
                             serviceIds, today);
    m_audit.record(&actor, QStringLiteral("EXTEND_SUBSCRIPTION"), QStringLiteral("Subscription"),
                   subscriptionId, QStringLiteral("Tęsinys #%1").arg(newId));
    return newId;
}

FinalAmount SubscriptionService::previewCompletion(const UserAccount& actor, int subscriptionId,
                                                   const QDate& actualEnd, const QDate& paidDate,
                                                   const QDate& today) const
{
    actor.requirePermission(Permission::ManageSubscriptions);
    auto subscription = load(subscriptionId);
    if (!subscription->isActive())
        throw BusinessRuleException(QStringLiteral("Užbaigti galima tik aktyvią narystę."));
    if (!actualEnd.isValid() || !paidDate.isValid())
        throw ValidationException(QStringLiteral("Nurodykite faktinę pabaigos ir apmokėjimo datas."));
    if (paidDate > today)
        throw ValidationException(QStringLiteral("Apmokėjimo data negali būti ateityje."));
    if (actualEnd < subscription->period().start())
        throw ValidationException(QStringLiteral("Faktinė pabaiga negali būti ankstesnė už narystės pradžią."));

    auto member = m_members.findById(subscription->memberId());
    if (!member)
        throw NotFoundException(QStringLiteral("Narys nerastas."));

    const QDate onDate = std::min(actualEnd, subscription->period().end());
    return m_calculator.finalAmount(*subscription, *member, paidDate, m_discount, onDate);
}

FinalAmount SubscriptionService::complete(const UserAccount& actor, int subscriptionId, const QDate& actualEnd,
                                          const QDate& paidDate, const QDate& today)
{
    const FinalAmount amount = previewCompletion(actor, subscriptionId, actualEnd, paidDate, today);
    auto subscription = load(subscriptionId);
    subscription->complete(actualEnd, paidDate, amount.lateFee, amount.discount);
    m_subscriptions.update(*subscription);
    m_audit.record(&actor, QStringLiteral("COMPLETE_SUBSCRIPTION"), QStringLiteral("Subscription"),
                   subscriptionId,
                   QStringLiteral("Preliminari %1, delspinigiai %2, nuolaida %3, galutinė %4")
                       .arg(amount.preliminary.toString(), amount.lateFee.toString(),
                            amount.discount.toString(), amount.total.toString()));
    return amount;
}

void SubscriptionService::cancel(const UserAccount& actor, int subscriptionId, const QDate& today)
{
    actor.requirePermission(Permission::ManageSubscriptions);
    auto subscription = load(subscriptionId);
    subscription->cancel(today);
    m_subscriptions.update(*subscription);
    m_audit.record(&actor, QStringLiteral("CANCEL_SUBSCRIPTION"), QStringLiteral("Subscription"), subscriptionId);
}

void SubscriptionService::requireCanView(const UserAccount& actor, int memberId) const
{
    if (actor.can(Permission::ViewAllSubscriptions) && actor.isActive())
        return;
    actor.requirePermission(Permission::ViewOwnSubscriptions);
    if (actor.linkedMemberId() != memberId)
        throw PermissionDeniedException(QStringLiteral("Galite matyti tik savo narystes."));
}

std::shared_ptr<Subscription> SubscriptionService::load(int subscriptionId) const
{
    auto subscription = m_subscriptions.findById(subscriptionId);
    if (!subscription)
        throw NotFoundException(QStringLiteral("Narystė nerasta."));
    return subscription;
}

std::vector<std::shared_ptr<Subscription>> SubscriptionService::listAll(const UserAccount& actor) const
{
    actor.requirePermission(Permission::ViewAllSubscriptions);
    return m_subscriptions.findAll();
}

std::vector<std::shared_ptr<Subscription>> SubscriptionService::listForMember(const UserAccount& actor,
                                                                              int memberId) const
{
    requireCanView(actor, memberId);
    return m_subscriptions.findByMember(memberId);
}

std::vector<std::shared_ptr<Subscription>> SubscriptionService::listMine(const UserAccount& actor) const
{
    actor.requirePermission(Permission::ViewOwnSubscriptions);
    return m_subscriptions.findByMember(actor.linkedMemberId());
}

std::vector<std::shared_ptr<Subscription>> SubscriptionService::listActiveOn(const UserAccount& actor,
                                                                             const QDate& date) const
{
    actor.requirePermission(Permission::ViewAllSubscriptions);
    std::vector<std::shared_ptr<Subscription>> result;
    for (auto& s : m_subscriptions.findAll())
        if (s->isActiveOn(date))
            result.push_back(s);
    return result;
}

std::shared_ptr<Subscription> SubscriptionService::findById(const UserAccount& actor, int subscriptionId) const
{
    auto subscription = load(subscriptionId);
    requireCanView(actor, subscription->memberId());
    return subscription;
}

ReportService::ReportService(ISubscriptionRepository& subscriptions, IMemberRepository& members,
                             IMembershipPlanRepository& plans)
    : m_subscriptions(subscriptions)
    , m_members(members)
    , m_plans(plans)
{
}

RevenueReport ReportService::revenue(const UserAccount& actor, const QDate& from, const QDate& to) const
{
    actor.requirePermission(Permission::ViewReports);
    if (!from.isValid() || !to.isValid())
        throw ValidationException(QStringLiteral("Nurodykite ataskaitos laikotarpį."));
    if (from > to)
        throw ValidationException(QStringLiteral("Laikotarpio pradžia negali būti vėlesnė už pabaigą."));

    QHash<int, QString> memberNames;
    for (const auto& m : m_members.findAll())
        memberNames.insert(m->id(), m->fullName());
    QHash<int, std::pair<QString, QString>> planInfo;
    for (const auto& p : m_plans.findAll())
        planInfo.insert(p->id(), { p->name(), p->typeDisplayName() });

    RevenueReport report;
    report.from = from;
    report.to = to;
    for (const auto& s : m_subscriptions.findPaidBetween(from, to)) {
        if (!s->finalPrice())
            continue;
        RevenueRow row;
        row.subscriptionId = s->id();
        row.paidDate = s->paidDate();
        row.memberName = memberNames.value(s->memberId());
        row.planName = planInfo.value(s->planId()).first;
        row.planType = planInfo.value(s->planId()).second;
        row.preliminary = s->preliminaryPrice();
        row.lateFee = s->lateFee();
        row.discount = s->discount();
        row.total = *s->finalPrice();

        report.totalPreliminary += row.preliminary;
        report.totalLateFees += row.lateFee;
        report.totalDiscounts += row.discount;
        report.totalRevenue += row.total;
        report.rows.push_back(row);
    }
    std::sort(report.rows.begin(), report.rows.end(), [](const RevenueRow& a, const RevenueRow& b) {
        return a.paidDate != b.paidDate ? a.paidDate < b.paidDate : a.subscriptionId < b.subscriptionId;
    });
    return report;
}

static QString csvField(QString text)
{
    if (text.contains(QLatin1Char(';')) || text.contains(QLatin1Char('"')) || text.contains(QLatin1Char('\n'))) {
        text.replace(QLatin1String("\""), QLatin1String("\"\""));
        return QLatin1Char('"') + text + QLatin1Char('"');
    }
    return text;
}

QString ReportService::toCsv(const RevenueReport& report)
{
    auto amount = [](const Money& m) { return m.toPlainString().replace(QLatin1Char('.'), QLatin1Char(',')); };

    QString csv;
    csv += QStringLiteral("Narystės Nr.;Apmokėta;Narys;Planas;Tipas;Preliminari kaina;Delspinigiai;Nuolaida;Galutinė suma\n");
    for (const auto& r : report.rows) {
        csv += QStringList{ QString::number(r.subscriptionId), r.paidDate.toString(Qt::ISODate),
                            csvField(r.memberName), csvField(r.planName), csvField(r.planType),
                            amount(r.preliminary), amount(r.lateFee), amount(r.discount), amount(r.total) }
                   .join(QLatin1Char(';'));
        csv += QLatin1Char('\n');
    }
    csv += QStringLiteral("Iš viso;;;;;%1;%2;%3;%4\n")
               .arg(amount(report.totalPreliminary), amount(report.totalLateFees),
                    amount(report.totalDiscounts), amount(report.totalRevenue));
    return csv;
}

void ReportService::exportCsv(const UserAccount& actor, const RevenueReport& report, const QString& filePath) const
{
    actor.requirePermission(Permission::ViewReports);
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        throw AppException(QStringLiteral("Nepavyko įrašyti failo: %1").arg(file.errorString()));
    file.write("\xEF\xBB\xBF");
    file.write(toCsv(report).toUtf8());
}
