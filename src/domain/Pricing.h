#pragma once

#include "domain/Entities.h"
#include "domain/Core.h"

#include <QDate>
#include <QString>
#include <algorithm>
#include <vector>

class IDiscount
{
public:
    virtual ~IDiscount() = default;
    virtual Money calculate(const Member& member, const Money& amount, const QDate& onDate) const = 0;
    virtual QString name() const = 0;
};

class NoDiscount : public IDiscount
{
public:
    Money calculate(const Member&, const Money&, const QDate&) const override { return {}; }
    QString name() const override { return QStringLiteral("Be nuolaidos"); }
};

class LoyaltyDiscount : public IDiscount
{
public:
    explicit LoyaltyDiscount(int minYears = 2, double percent = 5.0);

    Money calculate(const Member& member, const Money& amount, const QDate& onDate) const override;
    QString name() const override;

private:
    int m_minYears;
    double m_percent;
};

class LateFeePolicy
{
public:
    static constexpr int GraceDays = 7;
    static constexpr double PercentPerDay = 0.5;
    static constexpr double MaxPercent = 20.0;

    static QDate dueDate(const QDate& startDate) { return startDate.addDays(GraceDays); }

    static int lateDays(const QDate& startDate, const QDate& paidDate)
    {
        const qint64 days = dueDate(startDate).daysTo(paidDate);
        return days > 0 ? static_cast<int>(days) : 0;
    }

    static double latePercent(int lateDays)
    {
        return std::min(lateDays * PercentPerDay, MaxPercent);
    }

    static Money calculate(const Money& preliminary, const QDate& startDate, const QDate& paidDate)
    {
        return preliminary.percent(latePercent(lateDays(startDate, paidDate)));
    }
};

class IDiscount;
class Member;
class Membership;
class Service;

struct PriceBreakdown
{
    int days = 0;
    Money planPrice;
    Money servicesPrice;
    int serviceDiscountPercent = 0;
    Money total;
    std::vector<SubscriptionServiceLine> lines;
};

struct FinalAmount
{
    Money preliminary;
    int lateDays = 0;
    Money lateFee;
    Money discount;
    Money total;
};

class PricingCalculator
{
public:
    PriceBreakdown preliminary(const Membership& plan, const DateRange& period,
                               const std::vector<Service>& services) const;

    FinalAmount finalAmount(const Subscription& subscription, const Member& member,
                            const QDate& paidDate, const IDiscount& discount,
                            const QDate& onDate) const;
};
