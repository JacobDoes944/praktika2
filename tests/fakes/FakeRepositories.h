#pragma once
#include "data/Repositories.h"
#include "domain/Accounts.h"
#include "domain/Core.h"
#include "domain/Memberships.h"
#include "domain/Pricing.h"
#include "security/Security.h"
#include "services/AccountServices.h"
#include "services/ClubServices.h"
#include "services/SubscriptionServices.h"

#include <QDate>
#include <algorithm>
#include <memory>
#include <vector>

template <typename T, typename Interface>
class FakeCopyRepository : public Interface
{
public:
    std::shared_ptr<T> findById(int id) const override
    {
        for (const auto& item : m_items)
            if (item.id() == id)
                return std::make_shared<T>(item);
        return nullptr;
    }
    std::vector<std::shared_ptr<T>> findAll() const override
    {
        std::vector<std::shared_ptr<T>> result;
        for (const auto& item : m_items)
            result.push_back(std::make_shared<T>(item));
        return result;
    }
    int add(const T& entity) override
    {
        T copy = entity;
        copy.setId(++m_lastId);
        m_items.push_back(copy);
        return copy.id();
    }
    void update(const T& entity) override
    {
        for (auto& item : m_items)
            if (item.id() == entity.id()) {
                item = entity;
                return;
            }
        throw NotFoundException(QStringLiteral("Įrašas nerastas."));
    }
    void remove(int id) override
    {
        m_items.erase(std::remove_if(m_items.begin(), m_items.end(), [id](const T& i) { return i.id() == id; }),
                      m_items.end());
    }
    int count() const { return static_cast<int>(m_items.size()); }

protected:
    std::vector<T> m_items;
    int m_lastId = 0;
};

class FakeMemberRepository : public FakeCopyRepository<Member, IMemberRepository>
{
public:
    std::shared_ptr<Member> findByEmail(const QString& email) const override
    {
        for (const auto& m : m_items)
            if (m.email().compare(email.trimmed(), Qt::CaseInsensitive) == 0)
                return std::make_shared<Member>(m);
        return nullptr;
    }
    std::vector<std::shared_ptr<Member>> search(const QString& text) const override
    {
        std::vector<std::shared_ptr<Member>> result;
        for (const auto& m : m_items)
            if (m.fullName().contains(text, Qt::CaseInsensitive) || m.email().contains(text, Qt::CaseInsensitive))
                result.push_back(std::make_shared<Member>(m));
        return result;
    }
};

class FakeServiceRepository : public FakeCopyRepository<Service, IServiceRepository>
{
public:
    std::vector<Service> findByIds(const QList<int>& ids) const override
    {
        std::vector<Service> result;
        for (int id : ids) {
            auto s = findById(id);
            if (!s)
                throw NotFoundException(QStringLiteral("Paslauga nerasta."));
            result.push_back(*s);
        }
        return result;
    }
    std::vector<std::shared_ptr<Service>> findActive() const override
    {
        std::vector<std::shared_ptr<Service>> result;
        for (const auto& s : m_items)
            if (s.isActive())
                result.push_back(std::make_shared<Service>(s));
        return result;
    }
};

class FakeSubscriptionRepository : public ISubscriptionRepository
{
public:
    std::shared_ptr<Subscription> findById(int id) const override
    {
        for (const auto& s : m_items)
            if (s.id() == id)
                return std::make_shared<Subscription>(s);
        return nullptr;
    }
    std::vector<std::shared_ptr<Subscription>> findAll() const override
    {
        std::vector<std::shared_ptr<Subscription>> result;
        for (const auto& s : m_items)
            result.push_back(std::make_shared<Subscription>(s));
        return result;
    }
    int add(const Subscription& entity) override
    {
        Subscription copy = entity;
        copy.setId(++m_lastId);
        m_items.push_back(copy);
        return copy.id();
    }
    void update(const Subscription& entity) override
    {
        for (auto& s : m_items)
            if (s.id() == entity.id()) {
                s = entity;
                return;
            }
        throw NotFoundException(QStringLiteral("Narystė nerasta."));
    }
    void remove(int id) override
    {
        m_items.erase(std::remove_if(m_items.begin(), m_items.end(), [id](const Subscription& s) { return s.id() == id; }),
                      m_items.end());
    }
    std::vector<std::shared_ptr<Subscription>> findByMember(int memberId) const override
    {
        std::vector<std::shared_ptr<Subscription>> result;
        for (const auto& s : m_items)
            if (s.memberId() == memberId)
                result.push_back(std::make_shared<Subscription>(s));
        return result;
    }
    bool hasOverlappingActive(int memberId, const DateRange& period, int excludeId = 0) const override
    {
        return std::any_of(m_items.begin(), m_items.end(), [&](const Subscription& s) {
            return s.memberId() == memberId && s.id() != excludeId && s.isActive() && s.period().overlaps(period);
        });
    }
    bool hasAnyForMember(int memberId) const override
    {
        return std::any_of(m_items.begin(), m_items.end(), [&](const Subscription& s) { return s.memberId() == memberId; });
    }
    std::vector<std::shared_ptr<Subscription>> findPaidBetween(const QDate& from, const QDate& to) const override
    {
        std::vector<std::shared_ptr<Subscription>> result;
        for (const auto& s : m_items)
            if (s.status() == SubscriptionStatus::Completed && s.paidDate() >= from && s.paidDate() <= to)
                result.push_back(std::make_shared<Subscription>(s));
        return result;
    }
    int count() const { return static_cast<int>(m_items.size()); }

private:
    std::vector<Subscription> m_items;
    int m_lastId = 0;
};

class FakeUserRepository : public IUserRepository
{
public:
    std::shared_ptr<UserAccount> findById(int id) const override
    {
        for (const auto& u : m_items)
            if (u->id() == id)
                return u->clone();
        return nullptr;
    }
    std::vector<std::shared_ptr<UserAccount>> findAll() const override
    {
        std::vector<std::shared_ptr<UserAccount>> result;
        for (const auto& u : m_items)
            result.push_back(u->clone());
        return result;
    }
    int add(const UserAccount& entity) override
    {
        auto copy = entity.clone();
        copy->setId(++m_lastId);
        m_items.push_back(std::move(copy));
        return m_lastId;
    }
    void update(const UserAccount& entity) override
    {
        for (auto& u : m_items)
            if (u->id() == entity.id()) {
                u = entity.clone();
                return;
            }
        throw NotFoundException(QStringLiteral("Naudotojas nerastas."));
    }
    void remove(int id) override
    {
        m_items.erase(std::remove_if(m_items.begin(), m_items.end(), [id](const auto& u) { return u->id() == id; }),
                      m_items.end());
    }
    std::shared_ptr<UserAccount> findByUsername(const QString& username) const override
    {
        for (const auto& u : m_items)
            if (u->username().compare(username.trimmed(), Qt::CaseInsensitive) == 0)
                return u->clone();
        return nullptr;
    }
    std::shared_ptr<UserAccount> findByMemberId(int memberId) const override
    {
        for (const auto& u : m_items)
            if (memberId > 0 && u->linkedMemberId() == memberId)
                return u->clone();
        return nullptr;
    }

private:
    std::vector<std::unique_ptr<UserAccount>> m_items;
    int m_lastId = 0;
};

class FakePlanRepository : public IMembershipPlanRepository
{
public:
    std::shared_ptr<Membership> findById(int id) const override
    {
        for (const auto& p : m_items)
            if (p->id() == id)
                return p->clone();
        return nullptr;
    }
    std::vector<std::shared_ptr<Membership>> findAll() const override
    {
        std::vector<std::shared_ptr<Membership>> result;
        for (const auto& p : m_items)
            result.push_back(p->clone());
        return result;
    }
    int add(const Membership& entity) override
    {
        auto copy = entity.clone();
        copy->setId(++m_lastId);
        m_items.push_back(std::move(copy));
        return m_lastId;
    }
    void update(const Membership& entity) override
    {
        for (auto& p : m_items)
            if (p->id() == entity.id()) {
                p = entity.clone();
                return;
            }
        throw NotFoundException(QStringLiteral("Planas nerastas."));
    }
    void remove(int id) override
    {
        m_items.erase(std::remove_if(m_items.begin(), m_items.end(), [id](const auto& p) { return p->id() == id; }),
                      m_items.end());
    }
    std::vector<std::shared_ptr<Membership>> findActive() const override
    {
        std::vector<std::shared_ptr<Membership>> result;
        for (const auto& p : m_items)
            if (p->isActive())
                result.push_back(p->clone());
        return result;
    }

private:
    std::vector<std::unique_ptr<Membership>> m_items;
    int m_lastId = 0;
};

class FakeAuditRepository : public IAuditRepository
{
public:
    void log(const AuditEntry& entry) override { entries.push_back(entry); }
    std::vector<AuditEntry> findRecent(int limit) const override
    {
        std::vector<AuditEntry> result(entries.rbegin(), entries.rend());
        if (static_cast<int>(result.size()) > limit)
            result.resize(static_cast<size_t>(limit));
        return result;
    }
    bool contains(const QString& action) const
    {
        return std::any_of(entries.begin(), entries.end(), [&](const AuditEntry& e) { return e.action == action; });
    }
    std::vector<AuditEntry> entries;
};

class FakeTransactionManager : public ITransactionManager
{
public:
    void begin() override { ++begun; }
    void commit() override { ++committed; }
    void rollback() override { ++rolledBack; }
    int begun = 0, committed = 0, rolledBack = 0;
};

struct FakeWorld
{
    static QDate today() { return QDate(2026, 11, 30); }

    FakeMemberRepository members;
    FakeUserRepository users;
    FakePlanRepository plans;
    FakeServiceRepository services;
    FakeSubscriptionRepository subscriptions;
    FakeAuditRepository auditRepo;
    FakeTransactionManager tx;
    Sha256PasswordHasher hasher{ 10 };
    PricingCalculator calculator;
    LoyaltyDiscount discount{ 2, 5.0 };

    AuditService audit{ auditRepo };
    AuthService auth{ users, members, hasher, tx, audit };
    UserService userService{ users, members, hasher, audit };
    MemberService memberService{ members, subscriptions, users, audit };
    MembershipPlanService planService{ plans, audit };
    ServiceCatalogService catalog{ services, audit };
    SubscriptionService subscriptionService{ subscriptions, members, plans, services, calculator, discount, audit };

    int ona = 0;
    int petras = 0;
    int tomas = 0;
    int egle = 0;
    int ieva = 0;
    int darius = 0;
    int monthly = 0, annual = 0, dayPass = 0, oldMonthly = 0;
    int sauna = 0, trainer = 0, oldService = 0;
    std::shared_ptr<UserAccount> admin, manager, onaAccount, petrasAccount;

    FakeWorld()
    {
        ona = addMember("Ona", "Onaitė", "ona@example.lt", QDate(2029, 12, 31), MemberStatus::Active, QDate(2024, 2, 5));
        petras = addMember("Petras", "Petraitis", "petras@example.lt", QDate(2027, 12, 31), MemberStatus::Active,
                           QDate(2026, 10, 1));
        tomas = addMember("Tomas", "Tomaitis", "tomas@example.lt", QDate(2026, 11, 29), MemberStatus::Active,
                          QDate(2024, 1, 1));
        egle = addMember("Eglė", "Eglaitė", "egle@example.lt", QDate(2027, 12, 31), MemberStatus::Suspended,
                         QDate(2024, 1, 1));
        ieva = addMember("Ieva", "Ievaitė", "ieva@example.lt", QDate(2027, 12, 31), MemberStatus::Blocked,
                         QDate(2024, 1, 1));
        darius = addMember("Darius", "Dariauskas", "darius@example.lt", QDate(), MemberStatus::Active, QDate(2024, 1, 1));

        monthly = plans.add(*MembershipFactory::create("Monthly", 0, "Mėnesio", Money::fromCents(3500)));
        annual = plans.add(*MembershipFactory::create("Annual", 0, "Metinis", Money::fromCents(35000)));
        dayPass = plans.add(*MembershipFactory::create("DayPass", 0, "Dienos", Money::fromCents(800)));
        oldMonthly = plans.add(*MembershipFactory::create("Monthly", 0, "Senas", Money::fromCents(3000), {}, false));

        sauna = services.add(Service(0, "Sauna", Money::fromCents(80)));
        trainer = services.add(Service(0, "Treneris", Money::fromCents(300)));
        oldService = services.add(Service(0, "Solariumas", Money::fromCents(100), {}, false));

        admin = addUser(Role::Administrator, "admin", "Admin123!");
        manager = addUser(Role::Manager, "vadybininkas", "Vadyb123!");
        onaAccount = addUser(Role::Member, "ona", "Narys123!", ona);
        petrasAccount = addUser(Role::Member, "petras", "Narys123!", petras);
    }

    int addMember(const QString& first, const QString& last, const QString& email, const QDate& cert,
                  MemberStatus status, const QDate& registered)
    {
        Member m;
        m.setFirstName(first);
        m.setLastName(last);
        m.setEmail(email);
        m.setPhone("+37060000000");
        m.setBirthDate(QDate(1990, 1, 1), today());
        m.setHealthCertValidUntil(cert);
        m.setStatus(status);
        m.setRegisteredAt(registered);
        return members.add(m);
    }

    std::shared_ptr<UserAccount> addUser(Role role, const QString& username, const QString& password, int memberId = 0)
    {
        const QString salt = hasher.generateSalt();
        auto user = UserFactory::create(role, 0, username, hasher.hash(password, salt), salt, true, memberId);
        const int id = users.add(*user);
        return users.findById(id);
    }

    int addExistingSubscription(int memberId, int planId, const QDate& start, const QDate& end, qint64 priceCents)
    {
        return subscriptions.add(Subscription(memberId, planId, manager->id(), DateRange(start, end),
                                              Money::fromCents(priceCents)));
    }
};
