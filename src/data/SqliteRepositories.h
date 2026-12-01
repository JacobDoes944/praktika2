#pragma once

#include "data/Repositories.h"

#include <QDate>
#include <QString>
#include <QVariant>
#include <QHash>

namespace SqlHelpers {

inline QVariant dateOrNull(const QDate& date)
{
    return date.isValid() ? QVariant(date.toString(Qt::ISODate)) : QVariant(QMetaType::fromType<QString>());
}

inline QString dateText(const QDate& date)
{
    return date.toString(Qt::ISODate);
}

inline QDate toDate(const QVariant& value)
{
    return value.isNull() ? QDate() : QDate::fromString(value.toString(), Qt::ISODate);
}

inline QVariant idOrNull(int id)
{
    return id > 0 ? QVariant(id) : QVariant(QMetaType::fromType<int>());
}

}

class DatabaseManager;
class QSqlQuery;

class SqliteUserRepository : public IUserRepository
{
public:
    explicit SqliteUserRepository(DatabaseManager& db);

    std::shared_ptr<UserAccount> findById(int id) const override;
    std::vector<std::shared_ptr<UserAccount>> findAll() const override;
    int add(const UserAccount& user) override;
    void update(const UserAccount& user) override;
    void remove(int id) override;

    std::shared_ptr<UserAccount> findByUsername(const QString& username) const override;
    std::shared_ptr<UserAccount> findByMemberId(int memberId) const override;

private:
    static std::shared_ptr<UserAccount> map(const QSqlQuery& query);
    std::shared_ptr<UserAccount> findOne(const QString& whereClause, const QVariant& value) const;

    DatabaseManager& m_db;
};

class DatabaseManager;
class QSqlQuery;

class SqliteMemberRepository : public IMemberRepository
{
public:
    explicit SqliteMemberRepository(DatabaseManager& db);

    std::shared_ptr<Member> findById(int id) const override;
    std::vector<std::shared_ptr<Member>> findAll() const override;
    int add(const Member& member) override;
    void update(const Member& member) override;
    void remove(int id) override;

    std::shared_ptr<Member> findByEmail(const QString& email) const override;
    std::vector<std::shared_ptr<Member>> search(const QString& text) const override;

private:
    static std::shared_ptr<Member> map(const QSqlQuery& query);
    static void bindMember(QSqlQuery& query, const Member& member);
    std::vector<std::shared_ptr<Member>> readAll(QSqlQuery& query, const QString& context) const;

    DatabaseManager& m_db;
};

class DatabaseManager;
class QSqlQuery;

class SqliteMembershipPlanRepository : public IMembershipPlanRepository
{
public:
    explicit SqliteMembershipPlanRepository(DatabaseManager& db);

    std::shared_ptr<Membership> findById(int id) const override;
    std::vector<std::shared_ptr<Membership>> findAll() const override;
    int add(const Membership& plan) override;
    void update(const Membership& plan) override;
    void remove(int id) override;

    std::vector<std::shared_ptr<Membership>> findActive() const override;

private:
    static std::shared_ptr<Membership> map(const QSqlQuery& query);
    std::vector<std::shared_ptr<Membership>> readAll(QSqlQuery& query) const;

    DatabaseManager& m_db;
};

class DatabaseManager;
class QSqlQuery;

class SqliteServiceRepository : public IServiceRepository
{
public:
    explicit SqliteServiceRepository(DatabaseManager& db);

    std::shared_ptr<Service> findById(int id) const override;
    std::vector<std::shared_ptr<Service>> findAll() const override;
    int add(const Service& service) override;
    void update(const Service& service) override;
    void remove(int id) override;

    std::vector<Service> findByIds(const QList<int>& ids) const override;
    std::vector<std::shared_ptr<Service>> findActive() const override;

private:
    static Service map(const QSqlQuery& query);
    std::vector<std::shared_ptr<Service>> readAll(QSqlQuery& query) const;

    DatabaseManager& m_db;
};

class DatabaseManager;
class QSqlQuery;

class SqliteSubscriptionRepository : public ISubscriptionRepository
{
public:
    explicit SqliteSubscriptionRepository(DatabaseManager& db);

    std::shared_ptr<Subscription> findById(int id) const override;
    std::vector<std::shared_ptr<Subscription>> findAll() const override;
    int add(const Subscription& subscription) override;
    void update(const Subscription& subscription) override;
    void remove(int id) override;

    std::vector<std::shared_ptr<Subscription>> findByMember(int memberId) const override;
    bool hasOverlappingActive(int memberId, const DateRange& period, int excludeId = 0) const override;
    bool hasAnyForMember(int memberId) const override;
    std::vector<std::shared_ptr<Subscription>> findPaidBetween(const QDate& from, const QDate& to) const override;

private:
    using LinesById = QHash<int, std::vector<SubscriptionServiceLine>>;

    std::vector<std::shared_ptr<Subscription>> readAll(QSqlQuery& query, const QString& context) const;
    LinesById loadLines(int subscriptionId = 0) const;
    static std::shared_ptr<Subscription> map(const QSqlQuery& query, const LinesById& lines);

    DatabaseManager& m_db;
};

class DatabaseManager;

class SqliteAuditRepository : public IAuditRepository
{
public:
    explicit SqliteAuditRepository(DatabaseManager& db);

    void log(const AuditEntry& entry) override;
    std::vector<AuditEntry> findRecent(int limit) const override;

private:
    DatabaseManager& m_db;
};
