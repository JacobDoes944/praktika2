#include "data/SqliteRepositories.h"
#include "data/DatabaseManager.h"
#include "domain/Accounts.h"
#include "domain/Memberships.h"

#include <QSet>
#include <QStringList>

namespace {
const char* const UserSelectColumns =
    "SELECT Id, Username, PasswordHash, PasswordSalt, Role, MemberId, IsActive FROM Users ";
}

SqliteUserRepository::SqliteUserRepository(DatabaseManager& db)
    : m_db(db)
{
}

std::shared_ptr<UserAccount> SqliteUserRepository::map(const QSqlQuery& query)
{
    return UserFactory::create(roleFromDb(query.value(QStringLiteral("Role")).toString()),
                               query.value(QStringLiteral("Id")).toInt(),
                               query.value(QStringLiteral("Username")).toString(),
                               query.value(QStringLiteral("PasswordHash")).toString(),
                               query.value(QStringLiteral("PasswordSalt")).toString(),
                               query.value(QStringLiteral("IsActive")).toInt() == 1,
                               query.value(QStringLiteral("MemberId")).toInt());
}

std::shared_ptr<UserAccount> SqliteUserRepository::findOne(const QString& whereClause,
                                                           const QVariant& value) const
{
    QSqlQuery query = m_db.prepare(QLatin1String(UserSelectColumns) + whereClause);
    query.bindValue(QStringLiteral(":value"), value);
    m_db.exec(query, QStringLiteral("Naudotojo paieška"));
    return query.next() ? map(query) : nullptr;
}

std::shared_ptr<UserAccount> SqliteUserRepository::findById(int id) const
{
    return findOne(QStringLiteral("WHERE Id = :value"), id);
}

std::shared_ptr<UserAccount> SqliteUserRepository::findByUsername(const QString& username) const
{
    return findOne(QStringLiteral("WHERE Username = :value"), username.trimmed());
}

std::shared_ptr<UserAccount> SqliteUserRepository::findByMemberId(int memberId) const
{
    return findOne(QStringLiteral("WHERE MemberId = :value"), memberId);
}

std::vector<std::shared_ptr<UserAccount>> SqliteUserRepository::findAll() const
{
    QSqlQuery query = m_db.prepare(QLatin1String(UserSelectColumns) + QStringLiteral("ORDER BY Role, Username"));
    m_db.exec(query, QStringLiteral("Naudotojų sąrašas"));
    std::vector<std::shared_ptr<UserAccount>> result;
    while (query.next())
        result.push_back(map(query));
    return result;
}

int SqliteUserRepository::add(const UserAccount& user)
{
    QSqlQuery query = m_db.prepare(QStringLiteral(
        "INSERT INTO Users (Username, PasswordHash, PasswordSalt, Role, MemberId, IsActive) "
        "VALUES (:username, :hash, :salt, :role, :memberId, :active)"));
    query.bindValue(QStringLiteral(":username"), user.username());
    query.bindValue(QStringLiteral(":hash"), user.passwordHash());
    query.bindValue(QStringLiteral(":salt"), user.passwordSalt());
    query.bindValue(QStringLiteral(":role"), toDbString(user.role()));
    query.bindValue(QStringLiteral(":memberId"), SqlHelpers::idOrNull(user.linkedMemberId()));
    query.bindValue(QStringLiteral(":active"), user.isActive() ? 1 : 0);
    m_db.exec(query, QStringLiteral("Naudotojo kūrimas"));
    return query.lastInsertId().toInt();
}

void SqliteUserRepository::update(const UserAccount& user)
{
    QSqlQuery query = m_db.prepare(QStringLiteral(
        "UPDATE Users SET Username = :username, PasswordHash = :hash, PasswordSalt = :salt, "
        "Role = :role, MemberId = :memberId, IsActive = :active WHERE Id = :id"));
    query.bindValue(QStringLiteral(":username"), user.username());
    query.bindValue(QStringLiteral(":hash"), user.passwordHash());
    query.bindValue(QStringLiteral(":salt"), user.passwordSalt());
    query.bindValue(QStringLiteral(":role"), toDbString(user.role()));
    query.bindValue(QStringLiteral(":memberId"), SqlHelpers::idOrNull(user.linkedMemberId()));
    query.bindValue(QStringLiteral(":active"), user.isActive() ? 1 : 0);
    query.bindValue(QStringLiteral(":id"), user.id());
    m_db.exec(query, QStringLiteral("Naudotojo atnaujinimas"));
    if (query.numRowsAffected() == 0)
        throw NotFoundException(QStringLiteral("Naudotojas nerastas."));
}

void SqliteUserRepository::remove(int id)
{
    QSqlQuery query = m_db.prepare(QStringLiteral("DELETE FROM Users WHERE Id = :id"));
    query.bindValue(QStringLiteral(":id"), id);
    m_db.exec(query, QStringLiteral("Naudotojo šalinimas"));
    if (query.numRowsAffected() == 0)
        throw NotFoundException(QStringLiteral("Naudotojas nerastas."));
}

using namespace SqlHelpers;

namespace {
const char* const MemberSelectColumns =
    "SELECT Id, FirstName, LastName, Email, Phone, BirthDate, HealthCertValidUntil, Status, RegisteredAt "
    "FROM Members ";
}

SqliteMemberRepository::SqliteMemberRepository(DatabaseManager& db)
    : m_db(db)
{
}

std::shared_ptr<Member> SqliteMemberRepository::map(const QSqlQuery& query)
{
    auto member = std::make_shared<Member>();
    member->setId(query.value(QStringLiteral("Id")).toInt());
    member->setFirstName(query.value(QStringLiteral("FirstName")).toString());
    member->setLastName(query.value(QStringLiteral("LastName")).toString());
    member->setEmail(query.value(QStringLiteral("Email")).toString());
    member->setPhone(query.value(QStringLiteral("Phone")).toString());
    member->setBirthDate(toDate(query.value(QStringLiteral("BirthDate"))));
    member->setHealthCertValidUntil(toDate(query.value(QStringLiteral("HealthCertValidUntil"))));
    member->setStatus(memberStatusFromDb(query.value(QStringLiteral("Status")).toString()));
    member->setRegisteredAt(toDate(query.value(QStringLiteral("RegisteredAt"))));
    return member;
}

void SqliteMemberRepository::bindMember(QSqlQuery& query, const Member& member)
{
    query.bindValue(QStringLiteral(":firstName"), member.firstName());
    query.bindValue(QStringLiteral(":lastName"), member.lastName());
    query.bindValue(QStringLiteral(":email"), member.email());
    query.bindValue(QStringLiteral(":phone"), member.phone());
    query.bindValue(QStringLiteral(":birthDate"), dateText(member.birthDate()));
    query.bindValue(QStringLiteral(":cert"), dateOrNull(member.healthCertValidUntil()));
    query.bindValue(QStringLiteral(":status"), toDbString(member.status()));
    query.bindValue(QStringLiteral(":registeredAt"), dateText(member.registeredAt()));
}

std::vector<std::shared_ptr<Member>> SqliteMemberRepository::readAll(QSqlQuery& query,
                                                                     const QString& context) const
{
    m_db.exec(query, context);
    std::vector<std::shared_ptr<Member>> result;
    while (query.next())
        result.push_back(map(query));
    return result;
}

std::shared_ptr<Member> SqliteMemberRepository::findById(int id) const
{
    QSqlQuery query = m_db.prepare(QLatin1String(MemberSelectColumns) + QStringLiteral("WHERE Id = :id"));
    query.bindValue(QStringLiteral(":id"), id);
    auto rows = readAll(query, QStringLiteral("Nario paieška"));
    return rows.empty() ? nullptr : rows.front();
}

std::shared_ptr<Member> SqliteMemberRepository::findByEmail(const QString& email) const
{
    QSqlQuery query = m_db.prepare(QLatin1String(MemberSelectColumns) + QStringLiteral("WHERE Email = :email"));
    query.bindValue(QStringLiteral(":email"), email.trimmed());
    auto rows = readAll(query, QStringLiteral("Nario paieška pagal el. paštą"));
    return rows.empty() ? nullptr : rows.front();
}

std::vector<std::shared_ptr<Member>> SqliteMemberRepository::findAll() const
{
    QSqlQuery query = m_db.prepare(QLatin1String(MemberSelectColumns) + QStringLiteral("ORDER BY LastName, FirstName"));
    return readAll(query, QStringLiteral("Narių sąrašas"));
}

std::vector<std::shared_ptr<Member>> SqliteMemberRepository::search(const QString& text) const
{
    QSqlQuery query = m_db.prepare(QLatin1String(MemberSelectColumns) + QStringLiteral(
        "WHERE FirstName LIKE :text OR LastName LIKE :text OR Email LIKE :text OR Phone LIKE :text "
        "ORDER BY LastName, FirstName"));
    query.bindValue(QStringLiteral(":text"), QLatin1Char('%') + text.trimmed() + QLatin1Char('%'));
    return readAll(query, QStringLiteral("Narių paieška"));
}

int SqliteMemberRepository::add(const Member& member)
{
    QSqlQuery query = m_db.prepare(QStringLiteral(
        "INSERT INTO Members (FirstName, LastName, Email, Phone, BirthDate, HealthCertValidUntil, Status, RegisteredAt) "
        "VALUES (:firstName, :lastName, :email, :phone, :birthDate, :cert, :status, :registeredAt)"));
    bindMember(query, member);
    m_db.exec(query, QStringLiteral("Nario kūrimas"));
    return query.lastInsertId().toInt();
}

void SqliteMemberRepository::update(const Member& member)
{
    QSqlQuery query = m_db.prepare(QStringLiteral(
        "UPDATE Members SET FirstName = :firstName, LastName = :lastName, Email = :email, Phone = :phone, "
        "BirthDate = :birthDate, HealthCertValidUntil = :cert, Status = :status, RegisteredAt = :registeredAt "
        "WHERE Id = :id"));
    bindMember(query, member);
    query.bindValue(QStringLiteral(":id"), member.id());
    m_db.exec(query, QStringLiteral("Nario atnaujinimas"));
    if (query.numRowsAffected() == 0)
        throw NotFoundException(QStringLiteral("Narys nerastas."));
}

void SqliteMemberRepository::remove(int id)
{
    QSqlQuery query = m_db.prepare(QStringLiteral("DELETE FROM Members WHERE Id = :id"));
    query.bindValue(QStringLiteral(":id"), id);
    m_db.exec(query, QStringLiteral("Nario šalinimas"));
    if (query.numRowsAffected() == 0)
        throw NotFoundException(QStringLiteral("Narys nerastas."));
}

namespace {
const char* const MembershipPlanSelectColumns =
    "SELECT Id, Name, Type, BasePriceCents, Description, IsActive FROM MembershipPlans ";
}

SqliteMembershipPlanRepository::SqliteMembershipPlanRepository(DatabaseManager& db)
    : m_db(db)
{
}

std::shared_ptr<Membership> SqliteMembershipPlanRepository::map(const QSqlQuery& query)
{
    return MembershipFactory::create(query.value(QStringLiteral("Type")).toString(),
                                     query.value(QStringLiteral("Id")).toInt(),
                                     query.value(QStringLiteral("Name")).toString(),
                                     Money::fromCents(query.value(QStringLiteral("BasePriceCents")).toLongLong()),
                                     query.value(QStringLiteral("Description")).toString(),
                                     query.value(QStringLiteral("IsActive")).toInt() == 1);
}

std::vector<std::shared_ptr<Membership>> SqliteMembershipPlanRepository::readAll(QSqlQuery& query) const
{
    m_db.exec(query, QStringLiteral("Narystės planų skaitymas"));
    std::vector<std::shared_ptr<Membership>> result;
    while (query.next())
        result.push_back(map(query));
    return result;
}

std::shared_ptr<Membership> SqliteMembershipPlanRepository::findById(int id) const
{
    QSqlQuery query = m_db.prepare(QLatin1String(MembershipPlanSelectColumns) + QStringLiteral("WHERE Id = :id"));
    query.bindValue(QStringLiteral(":id"), id);
    auto rows = readAll(query);
    return rows.empty() ? nullptr : rows.front();
}

std::vector<std::shared_ptr<Membership>> SqliteMembershipPlanRepository::findAll() const
{
    QSqlQuery query = m_db.prepare(QLatin1String(MembershipPlanSelectColumns) + QStringLiteral("ORDER BY Type, Name"));
    return readAll(query);
}

std::vector<std::shared_ptr<Membership>> SqliteMembershipPlanRepository::findActive() const
{
    QSqlQuery query = m_db.prepare(QLatin1String(MembershipPlanSelectColumns) + QStringLiteral("WHERE IsActive = 1 ORDER BY Type, Name"));
    return readAll(query);
}

int SqliteMembershipPlanRepository::add(const Membership& plan)
{
    QSqlQuery query = m_db.prepare(QStringLiteral(
        "INSERT INTO MembershipPlans (Name, Type, BasePriceCents, Description, IsActive) "
        "VALUES (:name, :type, :price, :description, :active)"));
    query.bindValue(QStringLiteral(":name"), plan.name());
    query.bindValue(QStringLiteral(":type"), plan.typeName());
    query.bindValue(QStringLiteral(":price"), plan.basePrice().cents());
    query.bindValue(QStringLiteral(":description"), plan.description());
    query.bindValue(QStringLiteral(":active"), plan.isActive() ? 1 : 0);
    m_db.exec(query, QStringLiteral("Plano kūrimas"));
    return query.lastInsertId().toInt();
}

void SqliteMembershipPlanRepository::update(const Membership& plan)
{
    QSqlQuery query = m_db.prepare(QStringLiteral(
        "UPDATE MembershipPlans SET Name = :name, Type = :type, BasePriceCents = :price, "
        "Description = :description, IsActive = :active WHERE Id = :id"));
    query.bindValue(QStringLiteral(":name"), plan.name());
    query.bindValue(QStringLiteral(":type"), plan.typeName());
    query.bindValue(QStringLiteral(":price"), plan.basePrice().cents());
    query.bindValue(QStringLiteral(":description"), plan.description());
    query.bindValue(QStringLiteral(":active"), plan.isActive() ? 1 : 0);
    query.bindValue(QStringLiteral(":id"), plan.id());
    m_db.exec(query, QStringLiteral("Plano atnaujinimas"));
    if (query.numRowsAffected() == 0)
        throw NotFoundException(QStringLiteral("Planas nerastas."));
}

void SqliteMembershipPlanRepository::remove(int id)
{
    QSqlQuery query = m_db.prepare(QStringLiteral("DELETE FROM MembershipPlans WHERE Id = :id"));
    query.bindValue(QStringLiteral(":id"), id);
    m_db.exec(query, QStringLiteral("Plano šalinimas"));
    if (query.numRowsAffected() == 0)
        throw NotFoundException(QStringLiteral("Planas nerastas."));
}

namespace {
const char* const ServiceSelectColumns =
    "SELECT Id, Name, Description, PricePerDayCents, IsActive FROM Services ";
}

SqliteServiceRepository::SqliteServiceRepository(DatabaseManager& db)
    : m_db(db)
{
}

Service SqliteServiceRepository::map(const QSqlQuery& query)
{
    return Service(query.value(QStringLiteral("Id")).toInt(),
                   query.value(QStringLiteral("Name")).toString(),
                   Money::fromCents(query.value(QStringLiteral("PricePerDayCents")).toLongLong()),
                   query.value(QStringLiteral("Description")).toString(),
                   query.value(QStringLiteral("IsActive")).toInt() == 1);
}

std::vector<std::shared_ptr<Service>> SqliteServiceRepository::readAll(QSqlQuery& query) const
{
    m_db.exec(query, QStringLiteral("Paslaugų skaitymas"));
    std::vector<std::shared_ptr<Service>> result;
    while (query.next())
        result.push_back(std::make_shared<Service>(map(query)));
    return result;
}

std::shared_ptr<Service> SqliteServiceRepository::findById(int id) const
{
    QSqlQuery query = m_db.prepare(QLatin1String(ServiceSelectColumns) + QStringLiteral("WHERE Id = :id"));
    query.bindValue(QStringLiteral(":id"), id);
    auto rows = readAll(query);
    return rows.empty() ? nullptr : rows.front();
}

std::vector<std::shared_ptr<Service>> SqliteServiceRepository::findAll() const
{
    QSqlQuery query = m_db.prepare(QLatin1String(ServiceSelectColumns) + QStringLiteral("ORDER BY Name"));
    return readAll(query);
}

std::vector<std::shared_ptr<Service>> SqliteServiceRepository::findActive() const
{
    QSqlQuery query = m_db.prepare(QLatin1String(ServiceSelectColumns) + QStringLiteral("WHERE IsActive = 1 ORDER BY Name"));
    return readAll(query);
}

std::vector<Service> SqliteServiceRepository::findByIds(const QList<int>& ids) const
{
    std::vector<Service> result;
    if (ids.isEmpty())
        return result;

    QStringList placeholders;
    for (int i = 0; i < ids.size(); ++i)
        placeholders << QStringLiteral("?");
    QSqlQuery query = m_db.prepare(QLatin1String(ServiceSelectColumns)
                                   + QStringLiteral("WHERE Id IN (%1) ORDER BY Name").arg(placeholders.join(QStringLiteral(", "))));
    for (int i = 0; i < ids.size(); ++i)
        query.bindValue(i, ids.at(i));

    m_db.exec(query, QStringLiteral("Paslaugų paieška"));
    while (query.next())
        result.push_back(map(query));

    if (static_cast<qsizetype>(result.size()) != QSet<int>(ids.begin(), ids.end()).size())
        throw NotFoundException(QStringLiteral("Kai kurios pasirinktos paslaugos nerastos."));
    return result;
}

int SqliteServiceRepository::add(const Service& service)
{
    QSqlQuery query = m_db.prepare(QStringLiteral(
        "INSERT INTO Services (Name, Description, PricePerDayCents, IsActive) "
        "VALUES (:name, :description, :price, :active)"));
    query.bindValue(QStringLiteral(":name"), service.name());
    query.bindValue(QStringLiteral(":description"), service.description());
    query.bindValue(QStringLiteral(":price"), service.pricePerDay().cents());
    query.bindValue(QStringLiteral(":active"), service.isActive() ? 1 : 0);
    m_db.exec(query, QStringLiteral("Paslaugos kūrimas"));
    return query.lastInsertId().toInt();
}

void SqliteServiceRepository::update(const Service& service)
{
    QSqlQuery query = m_db.prepare(QStringLiteral(
        "UPDATE Services SET Name = :name, Description = :description, PricePerDayCents = :price, "
        "IsActive = :active WHERE Id = :id"));
    query.bindValue(QStringLiteral(":name"), service.name());
    query.bindValue(QStringLiteral(":description"), service.description());
    query.bindValue(QStringLiteral(":price"), service.pricePerDay().cents());
    query.bindValue(QStringLiteral(":active"), service.isActive() ? 1 : 0);
    query.bindValue(QStringLiteral(":id"), service.id());
    m_db.exec(query, QStringLiteral("Paslaugos atnaujinimas"));
    if (query.numRowsAffected() == 0)
        throw NotFoundException(QStringLiteral("Paslauga nerasta."));
}

void SqliteServiceRepository::remove(int id)
{
    QSqlQuery query = m_db.prepare(QStringLiteral("DELETE FROM Services WHERE Id = :id"));
    query.bindValue(QStringLiteral(":id"), id);
    m_db.exec(query, QStringLiteral("Paslaugos šalinimas"));
    if (query.numRowsAffected() == 0)
        throw NotFoundException(QStringLiteral("Paslauga nerasta."));
}

using namespace SqlHelpers;

namespace {
const char* const SubscriptionSelectColumns =
    "SELECT Id, MemberId, PlanId, CreatedByUserId, StartDate, EndDate, Status, PreliminaryPriceCents, "
    "PaidDate, ActualEndDate, LateFeeCents, DiscountCents, FinalPriceCents FROM Subscriptions ";
}

SqliteSubscriptionRepository::SqliteSubscriptionRepository(DatabaseManager& db)
    : m_db(db)
{
}

SqliteSubscriptionRepository::LinesById SqliteSubscriptionRepository::loadLines(int subscriptionId) const
{
    QString sql = QStringLiteral(
        "SELECT ss.SubscriptionId, ss.ServiceId, s.Name, ss.PriceCents "
        "FROM SubscriptionServices ss JOIN Services s ON s.Id = ss.ServiceId ");
    if (subscriptionId > 0)
        sql += QStringLiteral("WHERE ss.SubscriptionId = :id ");
    sql += QStringLiteral("ORDER BY s.Name");

    QSqlQuery query = m_db.prepare(sql);
    if (subscriptionId > 0)
        query.bindValue(QStringLiteral(":id"), subscriptionId);
    m_db.exec(query, QStringLiteral("Narystės paslaugų skaitymas"));

    LinesById result;
    while (query.next()) {
        SubscriptionServiceLine line;
        line.serviceId = query.value(1).toInt();
        line.serviceName = query.value(2).toString();
        line.price = Money::fromCents(query.value(3).toLongLong());
        result[query.value(0).toInt()].push_back(line);
    }
    return result;
}

std::shared_ptr<Subscription> SqliteSubscriptionRepository::map(const QSqlQuery& query, const LinesById& lines)
{
    const int id = query.value(QStringLiteral("Id")).toInt();
    auto subscription = std::make_shared<Subscription>(
        query.value(QStringLiteral("MemberId")).toInt(),
        query.value(QStringLiteral("PlanId")).toInt(),
        query.value(QStringLiteral("CreatedByUserId")).toInt(),
        DateRange(toDate(query.value(QStringLiteral("StartDate"))), toDate(query.value(QStringLiteral("EndDate")))),
        Money::fromCents(query.value(QStringLiteral("PreliminaryPriceCents")).toLongLong()),
        lines.value(id));
    subscription->setId(id);

    const QVariant finalPrice = query.value(QStringLiteral("FinalPriceCents"));
    subscription->restoreState(
        subscriptionStatusFromDb(query.value(QStringLiteral("Status")).toString()),
        toDate(query.value(QStringLiteral("PaidDate"))),
        toDate(query.value(QStringLiteral("ActualEndDate"))),
        Money::fromCents(query.value(QStringLiteral("LateFeeCents")).toLongLong()),
        Money::fromCents(query.value(QStringLiteral("DiscountCents")).toLongLong()),
        finalPrice.isNull() ? std::nullopt : std::optional<Money>(Money::fromCents(finalPrice.toLongLong())));
    return subscription;
}

std::vector<std::shared_ptr<Subscription>> SqliteSubscriptionRepository::readAll(QSqlQuery& query,
                                                                                 const QString& context) const
{
    m_db.exec(query, context);
    const LinesById lines = loadLines();
    std::vector<std::shared_ptr<Subscription>> result;
    while (query.next())
        result.push_back(map(query, lines));
    return result;
}

std::shared_ptr<Subscription> SqliteSubscriptionRepository::findById(int id) const
{
    QSqlQuery query = m_db.prepare(QLatin1String(SubscriptionSelectColumns) + QStringLiteral("WHERE Id = :id"));
    query.bindValue(QStringLiteral(":id"), id);
    m_db.exec(query, QStringLiteral("Narystės paieška"));
    if (!query.next())
        return nullptr;
    return map(query, loadLines(id));
}

std::vector<std::shared_ptr<Subscription>> SqliteSubscriptionRepository::findAll() const
{
    QSqlQuery query = m_db.prepare(QLatin1String(SubscriptionSelectColumns) + QStringLiteral("ORDER BY StartDate DESC, Id DESC"));
    return readAll(query, QStringLiteral("Narysčių sąrašas"));
}

std::vector<std::shared_ptr<Subscription>> SqliteSubscriptionRepository::findByMember(int memberId) const
{
    QSqlQuery query = m_db.prepare(QLatin1String(SubscriptionSelectColumns)
                                   + QStringLiteral("WHERE MemberId = :memberId ORDER BY StartDate DESC"));
    query.bindValue(QStringLiteral(":memberId"), memberId);
    return readAll(query, QStringLiteral("Nario narystės"));
}

std::vector<std::shared_ptr<Subscription>> SqliteSubscriptionRepository::findPaidBetween(const QDate& from,
                                                                                         const QDate& to) const
{
    QSqlQuery query = m_db.prepare(QLatin1String(SubscriptionSelectColumns) + QStringLiteral(
        "WHERE Status = 'Completed' AND PaidDate BETWEEN :from AND :to ORDER BY PaidDate"));
    query.bindValue(QStringLiteral(":from"), dateText(from));
    query.bindValue(QStringLiteral(":to"), dateText(to));
    return readAll(query, QStringLiteral("Pajamų ataskaita"));
}

bool SqliteSubscriptionRepository::hasOverlappingActive(int memberId, const DateRange& period,
                                                        int excludeId) const
{
    QSqlQuery query = m_db.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM Subscriptions "
        "WHERE MemberId = :memberId AND Status = 'Active' AND Id <> :excludeId "
        "AND StartDate < :end AND :start < EndDate"));
    query.bindValue(QStringLiteral(":memberId"), memberId);
    query.bindValue(QStringLiteral(":excludeId"), excludeId);
    query.bindValue(QStringLiteral(":start"), dateText(period.start()));
    query.bindValue(QStringLiteral(":end"), dateText(period.end()));
    m_db.exec(query, QStringLiteral("Persidengimo patikra"));
    return query.next() && query.value(0).toInt() > 0;
}

bool SqliteSubscriptionRepository::hasAnyForMember(int memberId) const
{
    QSqlQuery query = m_db.prepare(QStringLiteral("SELECT COUNT(*) FROM Subscriptions WHERE MemberId = :memberId"));
    query.bindValue(QStringLiteral(":memberId"), memberId);
    m_db.exec(query, QStringLiteral("Nario narysčių patikra"));
    return query.next() && query.value(0).toInt() > 0;
}

int SqliteSubscriptionRepository::add(const Subscription& subscription)
{
    TransactionGuard transaction(m_db);

    QSqlQuery query = m_db.prepare(QStringLiteral(
        "INSERT INTO Subscriptions (MemberId, PlanId, CreatedByUserId, StartDate, EndDate, Status, "
        "PreliminaryPriceCents, PaidDate, ActualEndDate, LateFeeCents, DiscountCents, FinalPriceCents) "
        "VALUES (:memberId, :planId, :createdBy, :start, :end, :status, :preliminary, :paid, :actualEnd, "
        ":lateFee, :discount, :final)"));
    query.bindValue(QStringLiteral(":memberId"), subscription.memberId());
    query.bindValue(QStringLiteral(":planId"), subscription.planId());
    query.bindValue(QStringLiteral(":createdBy"), subscription.createdByUserId());
    query.bindValue(QStringLiteral(":start"), dateText(subscription.period().start()));
    query.bindValue(QStringLiteral(":end"), dateText(subscription.period().end()));
    query.bindValue(QStringLiteral(":status"), toDbString(subscription.status()));
    query.bindValue(QStringLiteral(":preliminary"), subscription.preliminaryPrice().cents());
    query.bindValue(QStringLiteral(":paid"), dateOrNull(subscription.paidDate()));
    query.bindValue(QStringLiteral(":actualEnd"), dateOrNull(subscription.actualEndDate()));
    query.bindValue(QStringLiteral(":lateFee"), subscription.lateFee().cents());
    query.bindValue(QStringLiteral(":discount"), subscription.discount().cents());
    query.bindValue(QStringLiteral(":final"), subscription.finalPrice()
                                                  ? QVariant(subscription.finalPrice()->cents())
                                                  : QVariant(QMetaType::fromType<qlonglong>()));
    m_db.exec(query, QStringLiteral("Narystės kūrimas"));
    const int id = query.lastInsertId().toInt();

    QSqlQuery lineQuery = m_db.prepare(QStringLiteral(
        "INSERT INTO SubscriptionServices (SubscriptionId, ServiceId, PriceCents) VALUES (:sub, :service, :price)"));
    for (const auto& line : subscription.services()) {
        lineQuery.bindValue(QStringLiteral(":sub"), id);
        lineQuery.bindValue(QStringLiteral(":service"), line.serviceId);
        lineQuery.bindValue(QStringLiteral(":price"), line.price.cents());
        m_db.exec(lineQuery, QStringLiteral("Narystės paslaugos įrašymas"));
    }

    transaction.commit();
    return id;
}

void SqliteSubscriptionRepository::update(const Subscription& subscription)
{
    QSqlQuery query = m_db.prepare(QStringLiteral(
        "UPDATE Subscriptions SET StartDate = :start, EndDate = :end, Status = :status, "
        "PreliminaryPriceCents = :preliminary, PaidDate = :paid, ActualEndDate = :actualEnd, "
        "LateFeeCents = :lateFee, DiscountCents = :discount, FinalPriceCents = :final WHERE Id = :id"));
    query.bindValue(QStringLiteral(":start"), dateText(subscription.period().start()));
    query.bindValue(QStringLiteral(":end"), dateText(subscription.period().end()));
    query.bindValue(QStringLiteral(":status"), toDbString(subscription.status()));
    query.bindValue(QStringLiteral(":preliminary"), subscription.preliminaryPrice().cents());
    query.bindValue(QStringLiteral(":paid"), dateOrNull(subscription.paidDate()));
    query.bindValue(QStringLiteral(":actualEnd"), dateOrNull(subscription.actualEndDate()));
    query.bindValue(QStringLiteral(":lateFee"), subscription.lateFee().cents());
    query.bindValue(QStringLiteral(":discount"), subscription.discount().cents());
    query.bindValue(QStringLiteral(":final"), subscription.finalPrice()
                                                  ? QVariant(subscription.finalPrice()->cents())
                                                  : QVariant(QMetaType::fromType<qlonglong>()));
    query.bindValue(QStringLiteral(":id"), subscription.id());
    m_db.exec(query, QStringLiteral("Narystės atnaujinimas"));
    if (query.numRowsAffected() == 0)
        throw NotFoundException(QStringLiteral("Narystė nerasta."));
}

void SqliteSubscriptionRepository::remove(int id)
{
    QSqlQuery query = m_db.prepare(QStringLiteral("DELETE FROM Subscriptions WHERE Id = :id"));
    query.bindValue(QStringLiteral(":id"), id);
    m_db.exec(query, QStringLiteral("Narystės šalinimas"));
    if (query.numRowsAffected() == 0)
        throw NotFoundException(QStringLiteral("Narystė nerasta."));
}

SqliteAuditRepository::SqliteAuditRepository(DatabaseManager& db)
    : m_db(db)
{
}

void SqliteAuditRepository::log(const AuditEntry& entry)
{
    QSqlQuery query = m_db.prepare(QStringLiteral(
        "INSERT INTO AuditLog (UserId, Action, Entity, EntityId, Details) "
        "VALUES (:userId, :action, :entity, :entityId, :details)"));
    query.bindValue(QStringLiteral(":userId"), SqlHelpers::idOrNull(entry.userId));
    query.bindValue(QStringLiteral(":action"), entry.action);
    query.bindValue(QStringLiteral(":entity"), entry.entity);
    query.bindValue(QStringLiteral(":entityId"), SqlHelpers::idOrNull(entry.entityId));
    query.bindValue(QStringLiteral(":details"), entry.details);
    m_db.exec(query, QStringLiteral("Audito įrašas"));
}

std::vector<AuditEntry> SqliteAuditRepository::findRecent(int limit) const
{
    QSqlQuery query = m_db.prepare(QStringLiteral(
        "SELECT a.Id, a.UserId, COALESCE(u.Username, ''), a.Action, a.Entity, a.EntityId, a.Details, a.CreatedAt "
        "FROM AuditLog a LEFT JOIN Users u ON u.Id = a.UserId "
        "ORDER BY a.CreatedAt DESC, a.Id DESC LIMIT :limit"));
    query.bindValue(QStringLiteral(":limit"), limit);
    m_db.exec(query, QStringLiteral("Audito žurnalas"));

    std::vector<AuditEntry> result;
    while (query.next()) {
        AuditEntry entry;
        entry.id = query.value(0).toInt();
        entry.userId = query.value(1).toInt();
        entry.username = query.value(2).toString();
        entry.action = query.value(3).toString();
        entry.entity = query.value(4).toString();
        entry.entityId = query.value(5).toInt();
        entry.details = query.value(6).toString();
        entry.createdAt = query.value(7).toString();
        result.push_back(entry);
    }
    return result;
}
