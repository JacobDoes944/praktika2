#pragma once

#include "domain/Entities.h"
#include "domain/Core.h"
#include "domain/Memberships.h"

#include <QString>
#include <memory>
#include <vector>

class AuditService;
class IMemberRepository;
class ISubscriptionRepository;
class IUserRepository;
class UserAccount;

class MemberService
{
public:
    MemberService(IMemberRepository& members, ISubscriptionRepository& subscriptions,
                  IUserRepository& users, AuditService& audit);

    std::vector<std::shared_ptr<Member>> list(const UserAccount& actor) const;
    std::vector<std::shared_ptr<Member>> search(const UserAccount& actor, const QString& text) const;
    std::shared_ptr<Member> getById(const UserAccount& actor, int memberId) const;

    int create(const UserAccount& actor, const Member& member);
    void update(const UserAccount& actor, const Member& member);
    void remove(const UserAccount& actor, int memberId);

    std::shared_ptr<Member> myProfile(const UserAccount& actor) const;
    void updateOwnProfile(const UserAccount& actor, const QString& email, const QString& phone);

private:
    void ensureEmailFree(const QString& email, int ownMemberId) const;

    IMemberRepository& m_members;
    ISubscriptionRepository& m_subscriptions;
    IUserRepository& m_users;
    AuditService& m_audit;
};

class AuditService;
class IMembershipPlanRepository;
class UserAccount;

class MembershipPlanService
{
public:
    MembershipPlanService(IMembershipPlanRepository& plans, AuditService& audit);

    std::vector<std::shared_ptr<Membership>> listAll() const;
    std::vector<std::shared_ptr<Membership>> listActive() const;
    std::shared_ptr<Membership> getById(int planId) const;

    int create(const UserAccount& actor, const QString& typeName, const QString& name,
               const Money& basePrice, const QString& description);
    void update(const UserAccount& actor, int planId, const QString& name, const QString& description,
                bool isActive);
    void changePrice(const UserAccount& actor, int planId, const Money& newPrice);
    void remove(const UserAccount& actor, int planId);

private:
    IMembershipPlanRepository& m_plans;
    AuditService& m_audit;
};

class AuditService;
class IServiceRepository;
class UserAccount;

class ServiceCatalogService
{
public:
    ServiceCatalogService(IServiceRepository& services, AuditService& audit);

    std::vector<std::shared_ptr<Service>> listAll() const;
    std::vector<std::shared_ptr<Service>> listActive() const;

    int create(const UserAccount& actor, const QString& name, const QString& description,
               const Money& pricePerDay);
    void updateInfo(const UserAccount& actor, int serviceId, const QString& name,
                    const QString& description, bool isActive);
    void changePrice(const UserAccount& actor, int serviceId, const Money& newPrice);
    void remove(const UserAccount& actor, int serviceId);

private:
    std::shared_ptr<Service> getById(int serviceId) const;

    IServiceRepository& m_services;
    AuditService& m_audit;
};
