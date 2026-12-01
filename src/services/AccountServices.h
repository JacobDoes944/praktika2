#pragma once

#include "data/Repositories.h"
#include "domain/Accounts.h"

#include <QString>
#include <vector>
#include <QDate>
#include <memory>

class UserAccount;

class AuditService
{
public:
    explicit AuditService(IAuditRepository& repository);

    void record(const UserAccount* actor, const QString& action, const QString& entity,
                int entityId = 0, const QString& details = {});

    std::vector<AuditEntry> recent(const UserAccount& actor, int limit = 200) const;

private:
    IAuditRepository& m_repository;
};

class AuditService;
class IMemberRepository;
class IPasswordHasher;
class ITransactionManager;
class IUserRepository;
class UserAccount;

struct RegistrationData
{
    QString firstName;
    QString lastName;
    QString email;
    QString phone;
    QDate birthDate;
    QString username;
    QString password;
};

class AuthService
{
public:
    AuthService(IUserRepository& users, IMemberRepository& members, IPasswordHasher& hasher,
                ITransactionManager& transactions, AuditService& audit);

    std::shared_ptr<UserAccount> login(const QString& username, const QString& password);

    int registerMember(const RegistrationData& data, const QDate& today = QDate::currentDate());

    void changePassword(UserAccount& actor, const QString& currentPassword, const QString& newPassword);

private:
    IUserRepository& m_users;
    IMemberRepository& m_members;
    IPasswordHasher& m_hasher;
    ITransactionManager& m_transactions;
    AuditService& m_audit;
};

class AuditService;
class IMemberRepository;
class IPasswordHasher;
class IUserRepository;
class UserAccount;

class UserService
{
public:
    UserService(IUserRepository& users, IMemberRepository& members, IPasswordHasher& hasher,
                AuditService& audit);

    std::vector<std::shared_ptr<UserAccount>> listUsers(const UserAccount& actor) const;

    int createUser(const UserAccount& actor, const QString& username, const QString& password,
                   Role role, int memberId = 0);

    void updateUser(const UserAccount& actor, int userId, const QString& username, Role role,
                    int memberId, bool isActive);

    void resetPassword(const UserAccount& actor, int userId, const QString& newPassword);
    void removeUser(const UserAccount& actor, int userId);

private:
    void validateMemberLink(Role role, int memberId, int userId) const;

    IUserRepository& m_users;
    IMemberRepository& m_members;
    IPasswordHasher& m_hasher;
    AuditService& m_audit;
};
