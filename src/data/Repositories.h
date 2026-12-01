#pragma once

#include "domain/Accounts.h"
#include "domain/Entities.h"
#include "domain/Memberships.h"
#include "domain/Core.h"

#include <memory>
#include <vector>
#include <QString>
#include <QList>
#include <QDate>

template <typename T>
class IRepository
{
public:
    virtual ~IRepository() = default;

    virtual std::shared_ptr<T> findById(int id) const = 0;
    virtual std::vector<std::shared_ptr<T>> findAll() const = 0;

    virtual int add(const T& entity) = 0;
    virtual void update(const T& entity) = 0;
    virtual void remove(int id) = 0;
};

class ITransactionManager
{
public:
    virtual ~ITransactionManager() = default;
    virtual void begin() = 0;
    virtual void commit() = 0;
    virtual void rollback() = 0;
};

class TransactionGuard
{
public:
    explicit TransactionGuard(ITransactionManager& manager)
        : m_manager(manager)
    {
        m_manager.begin();
    }

    ~TransactionGuard()
    {
        if (!m_finished) {
            try {
                m_manager.rollback();
            } catch (...) {
            }
        }
    }

    void commit()
    {
        m_manager.commit();
        m_finished = true;
    }

    TransactionGuard(const TransactionGuard&) = delete;
    TransactionGuard& operator=(const TransactionGuard&) = delete;

private:
    ITransactionManager& m_manager;
    bool m_finished = false;
};

class IUserRepository : public IRepository<UserAccount>
{
public:
    virtual std::shared_ptr<UserAccount> findByUsername(const QString& username) const = 0;
    virtual std::shared_ptr<UserAccount> findByMemberId(int memberId) const = 0;
};

class IMemberRepository : public IRepository<Member>
{
public:
    virtual std::shared_ptr<Member> findByEmail(const QString& email) const = 0;
    virtual std::vector<std::shared_ptr<Member>> search(const QString& text) const = 0;
};

class IMembershipPlanRepository : public IRepository<Membership>
{
public:
    virtual std::vector<std::shared_ptr<Membership>> findActive() const = 0;
};

class IServiceRepository : public IRepository<Service>
{
public:
    virtual std::vector<Service> findByIds(const QList<int>& ids) const = 0;
    virtual std::vector<std::shared_ptr<Service>> findActive() const = 0;
};

class ISubscriptionRepository : public IRepository<Subscription>
{
public:
    virtual std::vector<std::shared_ptr<Subscription>> findByMember(int memberId) const = 0;

    virtual bool hasOverlappingActive(int memberId, const DateRange& period,
                                      int excludeId = 0) const = 0;

    virtual bool hasAnyForMember(int memberId) const = 0;

    virtual std::vector<std::shared_ptr<Subscription>> findPaidBetween(const QDate& from,
                                                                       const QDate& to) const = 0;
};

struct AuditEntry
{
    int id = 0;
    int userId = 0;
    QString username;
    QString action;
    QString entity;
    int entityId = 0;
    QString details;
    QString createdAt;
};

class IAuditRepository
{
public:
    virtual ~IAuditRepository() = default;
    virtual void log(const AuditEntry& entry) = 0;
    virtual std::vector<AuditEntry> findRecent(int limit) const = 0;
};
