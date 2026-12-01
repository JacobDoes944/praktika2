#include "domain/Entities.h"
#include "domain/Core.h"

#include <utility>

namespace {

int fullYearsBetween(const QDate& from, const QDate& to)
{
    int years = to.year() - from.year();
    if (to.month() < from.month() || (to.month() == from.month() && to.day() < from.day()))
        --years;
    return years;
}

}

void Member::setFirstName(const QString& firstName)
{
    if (!Validation::isValidPersonName(firstName))
        throw ValidationException(QStringLiteral("Vardas turi būti 2–50 raidžių."));
    m_firstName = firstName.trimmed();
}

void Member::setLastName(const QString& lastName)
{
    if (!Validation::isValidPersonName(lastName))
        throw ValidationException(QStringLiteral("Pavardė turi būti 2–50 raidžių."));
    m_lastName = lastName.trimmed();
}

void Member::setEmail(const QString& email)
{
    if (!Validation::isValidEmail(email))
        throw ValidationException(QStringLiteral("Neteisingas el. pašto formatas (pvz. vardas@pastas.lt)."));
    m_email = email.trimmed();
}

void Member::setPhone(const QString& phone)
{
    if (!Validation::isValidPhone(phone))
        throw ValidationException(QStringLiteral("Neteisingas telefono formatas (pvz. +37061234567)."));
    m_phone = phone.trimmed();
}

void Member::setBirthDate(const QDate& birthDate, const QDate& today)
{
    if (!birthDate.isValid() || birthDate > today)
        throw ValidationException(QStringLiteral("Neteisinga gimimo data."));
    if (fullYearsBetween(birthDate, today) < MinimumAge)
        throw ValidationException(
            QStringLiteral("Klubo nariu galima tapti nuo %1 metų.").arg(MinimumAge));
    m_birthDate = birthDate;
}

int Member::yearsInClub(const QDate& onDate) const
{
    if (!m_registeredAt.isValid() || onDate < m_registeredAt)
        return 0;
    return fullYearsBetween(m_registeredAt, onDate);
}

QString Member::eligibilityProblem(const DateRange& period) const
{
    if (m_status != MemberStatus::Active)
        return QStringLiteral("Nario %1 statusas – „%2“. Narystės sudaryti negalima.")
            .arg(fullName(), displayName(m_status));

    if (!hasHealthCert())
        return QStringLiteral("Nariui %1 neįvesta sveikatos pažyma.").arg(fullName());

    if (m_healthCertValidUntil < period.lastDay())
        return QStringLiteral("Nario %1 sveikatos pažyma galioja iki %2, o narystė baigiasi %3.")
            .arg(fullName(),
                 m_healthCertValidUntil.toString(Qt::ISODate),
                 period.lastDay().toString(Qt::ISODate));

    return {};
}

Service::Service(int id, const QString& name, const Money& pricePerDay,
                 const QString& description, bool isActive)
    : m_id(id)
    , m_isActive(isActive)
{
    setName(name);
    setPricePerDay(pricePerDay);
    setDescription(description);
}

void Service::setName(const QString& name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.length() < 2 || trimmed.length() > 60)
        throw ValidationException(QStringLiteral("Paslaugos pavadinimas turi būti 2–60 simbolių."));
    m_name = trimmed;
}

void Service::setPricePerDay(const Money& price)
{
    if (!price.isPositive())
        throw ValidationException(QStringLiteral("Paslaugos kaina turi būti didesnė už 0."));
    m_pricePerDay = price;
}

Subscription::Subscription(int memberId, int planId, int createdByUserId, const DateRange& period,
                           const Money& preliminaryPrice,
                           std::vector<SubscriptionServiceLine> services)
    : m_memberId(memberId)
    , m_planId(planId)
    , m_createdByUserId(createdByUserId)
    , m_period(period)
    , m_preliminaryPrice(preliminaryPrice)
    , m_services(std::move(services))
{
    if (memberId <= 0 || planId <= 0 || createdByUserId <= 0)
        throw ValidationException(QStringLiteral("Narystei būtina nurodyti narį, planą ir ją sudariusį darbuotoją."));
    if (!preliminaryPrice.isPositive())
        throw ValidationException(QStringLiteral("Narystės kaina turi būti didesnė už 0."));
}

Money Subscription::servicesTotal() const
{
    Money total;
    for (const auto& line : m_services)
        total += line.price;
    return total;
}

void Subscription::complete(const QDate& actualEndDate, const QDate& paidDate,
                            const Money& lateFee, const Money& discount)
{
    if (!isActive())
        throw BusinessRuleException(QStringLiteral("Užbaigti galima tik aktyvią narystę."));
    if (!actualEndDate.isValid())
        throw ValidationException(QStringLiteral("Nurodykite faktinę narystės pabaigos datą."));
    if (actualEndDate < m_period.start())
        throw ValidationException(QStringLiteral("Faktinė pabaigos data negali būti ankstesnė už narystės pradžią (%1).")
                                      .arg(m_period.start().toString(Qt::ISODate)));
    if (!paidDate.isValid())
        throw ValidationException(QStringLiteral("Nurodykite apmokėjimo datą."));
    if (lateFee.isNegative() || discount.isNegative())
        throw ValidationException(QStringLiteral("Delspinigiai ir nuolaida negali būti neigiami."));

    m_actualEndDate = actualEndDate > m_period.end() ? m_period.end() : actualEndDate;
    m_paidDate = paidDate;
    m_lateFee = lateFee;
    m_discount = discount;

    Money total = m_preliminaryPrice + lateFee - discount;
    if (total.isNegative())
        total = Money::fromCents(0);
    m_finalPrice = total;
    m_status = SubscriptionStatus::Completed;
}

void Subscription::cancel(const QDate& today)
{
    if (!isActive())
        throw BusinessRuleException(QStringLiteral("Atšaukti galima tik aktyvią narystę."));
    if (today >= m_period.start())
        throw BusinessRuleException(QStringLiteral("Narystė jau prasidėjo – ją galima tik užbaigti, ne atšaukti."));
    m_status = SubscriptionStatus::Cancelled;
    m_finalPrice = Money::fromCents(0);
}

void Subscription::restoreState(SubscriptionStatus status, const QDate& paidDate,
                                const QDate& actualEndDate, const Money& lateFee,
                                const Money& discount, std::optional<Money> finalPrice)
{
    m_status = status;
    m_paidDate = paidDate;
    m_actualEndDate = actualEndDate;
    m_lateFee = lateFee;
    m_discount = discount;
    m_finalPrice = finalPrice;
}
