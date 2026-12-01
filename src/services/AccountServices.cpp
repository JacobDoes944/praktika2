#include "services/AccountServices.h"
#include "domain/Accounts.h"
#include "domain/Core.h"
#include "data/Repositories.h"
#include "security/Security.h"

#include <QtDebug>

AuditService::AuditService(IAuditRepository& repository)
    : m_repository(repository)
{
}

void AuditService::record(const UserAccount* actor, const QString& action, const QString& entity,
                          int entityId, const QString& details)
{
    AuditEntry entry;
    entry.userId = actor ? actor->id() : 0;
    entry.action = action;
    entry.entity = entity;
    entry.entityId = entityId;
    entry.details = details;
    try {
        m_repository.log(entry);
    } catch (const AppException& e) {
        qWarning() << "Audito įrašo išsaugoti nepavyko:" << e.userMessage();
    }
}

std::vector<AuditEntry> AuditService::recent(const UserAccount& actor, int limit) const
{
    actor.requirePermission(Permission::ViewAudit);
    return m_repository.findRecent(limit);
}

AuthService::AuthService(IUserRepository& users, IMemberRepository& members, IPasswordHasher& hasher,
                         ITransactionManager& transactions, AuditService& audit)
    : m_users(users)
    , m_members(members)
    , m_hasher(hasher)
    , m_transactions(transactions)
    , m_audit(audit)
{
}

std::shared_ptr<UserAccount> AuthService::login(const QString& username, const QString& password)
{
    if (username.trimmed().isEmpty() || password.isEmpty())
        throw AuthenticationException(QStringLiteral("Įveskite prisijungimo vardą ir slaptažodį."));

    auto user = m_users.findByUsername(username.trimmed());
    if (!user || !m_hasher.verify(password, user->passwordSalt(), user->passwordHash())) {
        m_audit.record(nullptr, QStringLiteral("LOGIN_FAILED"), QStringLiteral("User"), 0, username.trimmed());
        throw AuthenticationException(QStringLiteral("Neteisingas prisijungimo vardas arba slaptažodis."));
    }
    if (!user->isActive())
        throw AuthenticationException(QStringLiteral("Paskyra išjungta. Kreipkitės į administratorių."));

    m_audit.record(user.get(), QStringLiteral("LOGIN"), QStringLiteral("User"), user->id());
    return user;
}

int AuthService::registerMember(const RegistrationData& data, const QDate& today)
{
    const QString passwordProblem = Validation::passwordProblem(data.password);
    if (!passwordProblem.isEmpty())
        throw ValidationException(passwordProblem);

    Member member;
    member.setFirstName(data.firstName);
    member.setLastName(data.lastName);
    member.setEmail(data.email);
    member.setPhone(data.phone);
    member.setBirthDate(data.birthDate, today);
    member.setStatus(MemberStatus::Active);
    member.setRegisteredAt(today);

    if (!Validation::isValidUsername(data.username))
        throw ValidationException(QStringLiteral(
            "Prisijungimo vardas turi būti 3–30 simbolių: raidės, skaičiai, „_“ arba „.“."));

    if (m_users.findByUsername(data.username))
        throw ValidationException(QStringLiteral("Toks prisijungimo vardas jau užimtas."));
    if (m_members.findByEmail(data.email))
        throw ValidationException(QStringLiteral("Toks el. paštas jau užregistruotas."));

    TransactionGuard transaction(m_transactions);
    const int memberId = m_members.add(member);
    const QString salt = m_hasher.generateSalt();
    MemberAccount account(0, data.username, m_hasher.hash(data.password, salt), salt, memberId);
    const int userId = m_users.add(account);
    transaction.commit();

    account.setId(userId);
    m_audit.record(&account, QStringLiteral("REGISTER"), QStringLiteral("Member"), memberId, member.fullName());
    return userId;
}

void AuthService::changePassword(UserAccount& actor, const QString& currentPassword, const QString& newPassword)
{
    if (!m_hasher.verify(currentPassword, actor.passwordSalt(), actor.passwordHash()))
        throw AuthenticationException(QStringLiteral("Dabartinis slaptažodis neteisingas."));

    const QString problem = Validation::passwordProblem(newPassword);
    if (!problem.isEmpty())
        throw ValidationException(problem);

    const QString salt = m_hasher.generateSalt();
    actor.setPassword(m_hasher.hash(newPassword, salt), salt);
    m_users.update(actor);
    m_audit.record(&actor, QStringLiteral("CHANGE_PASSWORD"), QStringLiteral("User"), actor.id());
}

UserService::UserService(IUserRepository& users, IMemberRepository& members, IPasswordHasher& hasher,
                         AuditService& audit)
    : m_users(users)
    , m_members(members)
    , m_hasher(hasher)
    , m_audit(audit)
{
}

std::vector<std::shared_ptr<UserAccount>> UserService::listUsers(const UserAccount& actor) const
{
    actor.requirePermission(Permission::ManageUsers);
    return m_users.findAll();
}

void UserService::validateMemberLink(Role role, int memberId, int userId) const
{
    if (role != Role::Member)
        return;
    if (!m_members.findById(memberId))
        throw ValidationException(QStringLiteral("Nario paskyrai pasirinkite esamą narį."));
    auto existing = m_users.findByMemberId(memberId);
    if (existing && existing->id() != userId)
        throw BusinessRuleException(QStringLiteral("Šis narys jau turi prisijungimo paskyrą („%1“).")
                                        .arg(existing->username()));
}

int UserService::createUser(const UserAccount& actor, const QString& username, const QString& password,
                            Role role, int memberId)
{
    actor.requirePermission(Permission::ManageUsers);

    const QString problem = Validation::passwordProblem(password);
    if (!problem.isEmpty())
        throw ValidationException(problem);
    if (m_users.findByUsername(username))
        throw ValidationException(QStringLiteral("Toks prisijungimo vardas jau užimtas."));
    validateMemberLink(role, memberId, 0);

    const QString salt = m_hasher.generateSalt();
    auto user = UserFactory::create(role, 0, username.trimmed(), m_hasher.hash(password, salt), salt,
                                    true, role == Role::Member ? memberId : 0);
    const int id = m_users.add(*user);
    m_audit.record(&actor, QStringLiteral("CREATE_USER"), QStringLiteral("User"), id,
                   QStringLiteral("%1 (%2)").arg(user->username(), displayName(role)));
    return id;
}

void UserService::updateUser(const UserAccount& actor, int userId, const QString& username, Role role,
                             int memberId, bool isActive)
{
    actor.requirePermission(Permission::ManageUsers);

    auto existing = m_users.findById(userId);
    if (!existing)
        throw NotFoundException(QStringLiteral("Naudotojas nerastas."));
    if (userId == actor.id() && (role != actor.role() || !isActive))
        throw BusinessRuleException(QStringLiteral("Negalite pakeisti savo rolės ar išjungti savo paskyros."));

    auto other = m_users.findByUsername(username);
    if (other && other->id() != userId)
        throw ValidationException(QStringLiteral("Toks prisijungimo vardas jau užimtas."));
    validateMemberLink(role, memberId, userId);

    auto updated = UserFactory::create(role, userId, username.trimmed(), existing->passwordHash(),
                                       existing->passwordSalt(), isActive,
                                       role == Role::Member ? memberId : 0);
    m_users.update(*updated);
    m_audit.record(&actor, QStringLiteral("UPDATE_USER"), QStringLiteral("User"), userId,
                   QStringLiteral("%1, rolė: %2, aktyvus: %3")
                       .arg(updated->username(), displayName(role), isActive ? QStringLiteral("taip") : QStringLiteral("ne")));
}

void UserService::resetPassword(const UserAccount& actor, int userId, const QString& newPassword)
{
    actor.requirePermission(Permission::ManageUsers);

    const QString problem = Validation::passwordProblem(newPassword);
    if (!problem.isEmpty())
        throw ValidationException(problem);

    auto user = m_users.findById(userId);
    if (!user)
        throw NotFoundException(QStringLiteral("Naudotojas nerastas."));
    const QString salt = m_hasher.generateSalt();
    user->setPassword(m_hasher.hash(newPassword, salt), salt);
    m_users.update(*user);
    m_audit.record(&actor, QStringLiteral("RESET_PASSWORD"), QStringLiteral("User"), userId);
}

void UserService::removeUser(const UserAccount& actor, int userId)
{
    actor.requirePermission(Permission::ManageUsers);
    if (userId == actor.id())
        throw BusinessRuleException(QStringLiteral("Negalite ištrinti savo paskyros."));
    m_users.remove(userId);
    m_audit.record(&actor, QStringLiteral("DELETE_USER"), QStringLiteral("User"), userId);
}
