#include "domain/Pricing.h"
#include "domain/Entities.h"
#include "domain/Core.h"
#include "domain/Memberships.h"


LoyaltyDiscount::LoyaltyDiscount(int minYears, double percent)
    : m_minYears(minYears)
    , m_percent(percent)
{
}

Money LoyaltyDiscount::calculate(const Member& member, const Money& amount, const QDate& onDate) const
{
    if (member.yearsInClub(onDate) >= m_minYears)
        return amount.percent(m_percent);
    return {};
}

QString LoyaltyDiscount::name() const
{
    return QStringLiteral("Lojalumo nuolaida %1 % (klube ≥ %2 m.)").arg(m_percent).arg(m_minYears);
}

PriceBreakdown PricingCalculator::preliminary(const Membership& plan, const DateRange& period,
                                              const std::vector<Service>& services) const
{
    if (!plan.isActive())
        throw BusinessRuleException(QStringLiteral("Planas „%1“ nebeparduodamas.").arg(plan.name()));

    plan.validatePeriod(period);

    PriceBreakdown result;
    result.days = period.days();
    result.planPrice = plan.calculateBasePrice(result.days);
    result.serviceDiscountPercent = plan.serviceDiscountPercent();

    for (const Service& service : services) {
        if (!service.isActive())
            throw BusinessRuleException(QStringLiteral("Paslauga „%1“ nebeteikiama.").arg(service.name()));

        const Money full = service.pricePerDay() * result.days;
        const Money price = full - full.percent(result.serviceDiscountPercent);
        result.lines.push_back({ service.id(), service.name(), price });
        result.servicesPrice += price;
    }

    result.total = result.planPrice + result.servicesPrice;
    return result;
}

FinalAmount PricingCalculator::finalAmount(const Subscription& subscription, const Member& member,
                                           const QDate& paidDate, const IDiscount& discount,
                                           const QDate& onDate) const
{
    if (!paidDate.isValid())
        throw ValidationException(QStringLiteral("Nurodykite apmokėjimo datą."));

    FinalAmount result;
    result.preliminary = subscription.preliminaryPrice();
    result.lateDays = LateFeePolicy::lateDays(subscription.period().start(), paidDate);
    result.lateFee = LateFeePolicy::calculate(result.preliminary, subscription.period().start(), paidDate);
    result.discount = discount.calculate(member, result.preliminary, onDate);

    result.total = result.preliminary + result.lateFee - result.discount;
    if (result.total.isNegative())
        result.total = Money::fromCents(0);
    return result;
}
