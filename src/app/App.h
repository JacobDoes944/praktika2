#pragma once

#include "domain/Accounts.h"
#include "data/DatabaseManager.h"
#include "data/SqliteRepositories.h"
#include "domain/Pricing.h"
#include "security/Security.h"
#include "services/AccountServices.h"
#include "services/ClubServices.h"
#include "services/SubscriptionServices.h"

#include <memory>
#include <QString>

class Session
{
public:
    void start(std::shared_ptr<UserAccount> user);
    void end();

    bool isActive() const { return static_cast<bool>(m_user); }
    std::shared_ptr<UserAccount> user() const { return m_user; }

private:
    std::shared_ptr<UserAccount> m_user;
};

class AppContext
{
public:
    explicit AppContext(const QString& databasePath);

    AppContext(const AppContext&) = delete;
    AppContext& operator=(const AppContext&) = delete;

    static QString defaultDatabasePath();
    const QString& databasePath() const { return m_databasePath; }

    AuthService& auth() { return m_auth; }
    UserService& users() { return m_users; }
    MemberService& members() { return m_members; }
    MembershipPlanService& plans() { return m_plans; }
    ServiceCatalogService& catalog() { return m_catalog; }
    SubscriptionService& subscriptions() { return m_subscriptions; }
    ReportService& reports() { return m_reports; }
    AuditService& audit() { return m_audit; }

private:
    QString m_databasePath;
    DatabaseManager m_db;

    SqliteUserRepository m_userRepo;
    SqliteMemberRepository m_memberRepo;
    SqliteMembershipPlanRepository m_planRepo;
    SqliteServiceRepository m_serviceRepo;
    SqliteSubscriptionRepository m_subscriptionRepo;
    SqliteAuditRepository m_auditRepo;

    Sha256PasswordHasher m_hasher;
    PricingCalculator m_calculator;
    LoyaltyDiscount m_discount;

    AuditService m_audit;
    AuthService m_auth;
    UserService m_users;
    MemberService m_members;
    MembershipPlanService m_plans;
    ServiceCatalogService m_catalog;
    SubscriptionService m_subscriptions;
    ReportService m_reports;
};
