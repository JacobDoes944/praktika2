#pragma once

#include "domain/Core.h"
#include "domain/Entities.h"
#include "domain/Pricing.h"

#include <QDate>
#include <QList>
#include <memory>
#include <vector>
#include <QString>

class AuditService;
class IDiscount;
class IMemberRepository;
class IMembershipPlanRepository;
class IServiceRepository;
class ISubscriptionRepository;
class ITransactionManager;
class UserAccount;

class SubscriptionService
{
public:
    SubscriptionService(ISubscriptionRepository& subscriptions, IMemberRepository& members,
                        IMembershipPlanRepository& plans, IServiceRepository& services,
                        const PricingCalculator& calculator, const IDiscount& discount,
                        AuditService& audit);

    PriceBreakdown previewPrice(const UserAccount& actor, int memberId, int planId,
                                const DateRange& period, const QList<int>& serviceIds,
                                const QDate& today = QDate::currentDate()) const;

    int create(const UserAccount& actor, int memberId, int planId, const DateRange& period,
               const QList<int>& serviceIds, const QDate& today = QDate::currentDate());

    int extend(const UserAccount& actor, int subscriptionId, const QDate& newEnd,
               const QDate& today = QDate::currentDate());

    FinalAmount previewCompletion(const UserAccount& actor, int subscriptionId, const QDate& actualEnd,
                                  const QDate& paidDate, const QDate& today = QDate::currentDate()) const;
    FinalAmount complete(const UserAccount& actor, int subscriptionId, const QDate& actualEnd,
                         const QDate& paidDate, const QDate& today = QDate::currentDate());

    void cancel(const UserAccount& actor, int subscriptionId, const QDate& today = QDate::currentDate());

    std::vector<std::shared_ptr<Subscription>> listAll(const UserAccount& actor) const;
    std::vector<std::shared_ptr<Subscription>> listForMember(const UserAccount& actor, int memberId) const;
    std::vector<std::shared_ptr<Subscription>> listMine(const UserAccount& actor) const;
    std::vector<std::shared_ptr<Subscription>> listActiveOn(const UserAccount& actor, const QDate& date) const;
    std::shared_ptr<Subscription> findById(const UserAccount& actor, int subscriptionId) const;

private:
    PriceBreakdown checkAndPrice(int memberId, int planId, const DateRange& period,
                                 const QList<int>& serviceIds, const QDate& today,
                                 int excludeSubscriptionId) const;
    void requireCanView(const UserAccount& actor, int memberId) const;
    std::shared_ptr<Subscription> load(int subscriptionId) const;

    ISubscriptionRepository& m_subscriptions;
    IMemberRepository& m_members;
    IMembershipPlanRepository& m_plans;
    IServiceRepository& m_services;
    const PricingCalculator& m_calculator;
    const IDiscount& m_discount;
    AuditService& m_audit;
};

class IMemberRepository;
class IMembershipPlanRepository;
class ISubscriptionRepository;
class UserAccount;

struct RevenueRow
{
    int subscriptionId = 0;
    QDate paidDate;
    QString memberName;
    QString planName;
    QString planType;
    Money preliminary;
    Money lateFee;
    Money discount;
    Money total;
};

struct RevenueReport
{
    QDate from;
    QDate to;
    std::vector<RevenueRow> rows;
    Money totalPreliminary;
    Money totalLateFees;
    Money totalDiscounts;
    Money totalRevenue;
};

class ReportService
{
public:
    ReportService(ISubscriptionRepository& subscriptions, IMemberRepository& members,
                  IMembershipPlanRepository& plans);

    RevenueReport revenue(const UserAccount& actor, const QDate& from, const QDate& to) const;

    static QString toCsv(const RevenueReport& report);
    void exportCsv(const UserAccount& actor, const RevenueReport& report, const QString& filePath) const;

private:
    ISubscriptionRepository& m_subscriptions;
    IMemberRepository& m_members;
    IMembershipPlanRepository& m_plans;
};
