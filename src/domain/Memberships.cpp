#include "domain/Memberships.h"
#include "domain/Core.h"


Membership::Membership(int id, const QString& name, const Money& basePrice,
                       const QString& description, bool isActive)
    : m_id(id)
    , m_isActive(isActive)
{
    setName(name);
    setBasePrice(basePrice);
    setDescription(description);
}

void Membership::setName(const QString& name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.length() < 2 || trimmed.length() > 60)
        throw ValidationException(QStringLiteral("Plano pavadinimas turi būti 2–60 simbolių."));
    m_name = trimmed;
}

void Membership::setBasePrice(const Money& price)
{
    if (!price.isPositive())
        throw ValidationException(QStringLiteral("Plano kaina turi būti didesnė už 0."));
    m_basePrice = price;
}

void Membership::validatePeriod(const DateRange& period) const
{
    const int days = period.days();
    if (days < minDays() || days > maxDays())
        throw ValidationException(
            QStringLiteral("Plano tipui „%1“ leidžiama trukmė yra %2–%3 d., o pasirinkta %4 d.")
                .arg(typeDisplayName())
                .arg(minDays())
                .arg(maxDays())
                .arg(days));
}

qint64 Membership::periodsStarted(int days, int periodDays)
{
    return (static_cast<qint64>(days) + periodDays - 1) / periodDays;
}

void Membership::requirePositiveDays(int days) const
{
    if (days <= 0)
        throw ValidationException(QStringLiteral("Narystės trukmė turi būti bent 1 diena."));
}

MonthlyMembership::MonthlyMembership(int id, const QString& name, const Money& basePrice,
                                     const QString& description, bool isActive)
    : Membership(id, name, basePrice, description, isActive)
{
}

Money MonthlyMembership::calculateBasePrice(int days) const
{
    requirePositiveDays(days);
    return basePrice() * periodsStarted(days, 30);
}

QString MonthlyMembership::pricingRule() const
{
    return QStringLiteral("%1 už kiekvienas pradėtas 30 d.").arg(basePrice().toString());
}

int MonthlyMembership::maxDays() const
{
    return 365;
}

std::unique_ptr<Membership> MonthlyMembership::clone() const
{
    return std::make_unique<MonthlyMembership>(*this);
}

AnnualMembership::AnnualMembership(int id, const QString& name, const Money& basePrice,
                                   const QString& description, bool isActive)
    : Membership(id, name, basePrice, description, isActive)
{
}

Money AnnualMembership::calculateBasePrice(int days) const
{
    requirePositiveDays(days);
    return basePrice() * periodsStarted(days, 365);
}

QString AnnualMembership::pricingRule() const
{
    return QStringLiteral("%1 už kiekvienus pradėtus metus; paslaugoms −%2 %")
        .arg(basePrice().toString())
        .arg(serviceDiscountPercent());
}

int AnnualMembership::maxDays() const
{
    return 3 * 365;
}

std::unique_ptr<Membership> AnnualMembership::clone() const
{
    return std::make_unique<AnnualMembership>(*this);
}

DayPassMembership::DayPassMembership(int id, const QString& name, const Money& basePrice,
                                     const QString& description, bool isActive)
    : Membership(id, name, basePrice, description, isActive)
{
}

Money DayPassMembership::calculateBasePrice(int days) const
{
    requirePositiveDays(days);
    return basePrice() * days;
}

QString DayPassMembership::pricingRule() const
{
    return QStringLiteral("%1 už dieną").arg(basePrice().toString());
}

int DayPassMembership::maxDays() const
{
    return 7;
}

std::unique_ptr<Membership> DayPassMembership::clone() const
{
    return std::make_unique<DayPassMembership>(*this);
}

std::unique_ptr<Membership> MembershipFactory::create(const QString& typeName, int id,
                                                      const QString& name, const Money& basePrice,
                                                      const QString& description, bool isActive)
{
    if (typeName == QLatin1String("Monthly"))
        return std::make_unique<MonthlyMembership>(id, name, basePrice, description, isActive);
    if (typeName == QLatin1String("Annual"))
        return std::make_unique<AnnualMembership>(id, name, basePrice, description, isActive);
    if (typeName == QLatin1String("DayPass"))
        return std::make_unique<DayPassMembership>(id, name, basePrice, description, isActive);

    throw ValidationException(QStringLiteral("Nežinomas narystės tipas: %1").arg(typeName));
}

QStringList MembershipFactory::availableTypes()
{
    return { QStringLiteral("Monthly"), QStringLiteral("Annual"), QStringLiteral("DayPass") };
}

QString MembershipFactory::typeDisplayName(const QString& typeName)
{
    if (typeName == QLatin1String("Monthly")) return QStringLiteral("Mėnesinė");
    if (typeName == QLatin1String("Annual"))  return QStringLiteral("Metinė");
    if (typeName == QLatin1String("DayPass")) return QStringLiteral("Dienos bilietas");
    return typeName;
}
