#pragma once

#include "domain/Core.h"

#include <QString>
#include <memory>

enum class Role { Administrator, Manager, Member };

inline QString toDbString(Role role)
{
    switch (role) {
    case Role::Administrator: return QStringLiteral("Administrator");
    case Role::Manager:       return QStringLiteral("Manager");
    case Role::Member:        return QStringLiteral("Member");
    }
    return {};
}

inline Role roleFromDb(const QString& text)
{
    if (text == QLatin1String("Administrator")) return Role::Administrator;
    if (text == QLatin1String("Manager"))       return Role::Manager;
    if (text == QLatin1String("Member"))        return Role::Member;
    throw ValidationException(QStringLiteral("Nežinoma rolė: %1").arg(text));
}

inline QString displayName(Role role)
{
    switch (role) {
    case Role::Administrator: return QStringLiteral("Administratorius");
    case Role::Manager:       return QStringLiteral("Vadybininkas");
    case Role::Member:        return QStringLiteral("Narys");
    }
    return {};
}

enum class Permission {
    ManageUsers,
    ManageServices,
    EditServicePrices,
    ViewMembers,
    ManageMembers,
    ManagePlans,
    EditPlanPrices,
    ManageSubscriptions,
    ViewAllSubscriptions,
    ViewOwnSubscriptions,
    EditOwnProfile,
    ViewReports,
    ViewAudit
};

inline QString displayName(Permission permission)
{
    switch (permission) {
    case Permission::ManageUsers:          return QStringLiteral("naudotojų paskyrų valdymas");
    case Permission::ManageServices:       return QStringLiteral("paslaugų valdymas");
    case Permission::EditServicePrices:    return QStringLiteral("paslaugų kainų keitimas");
    case Permission::ViewMembers:          return QStringLiteral("narių peržiūra");
    case Permission::ManageMembers:        return QStringLiteral("narių valdymas");
    case Permission::ManagePlans:          return QStringLiteral("narystės planų valdymas");
    case Permission::EditPlanPrices:       return QStringLiteral("planų kainų keitimas");
    case Permission::ManageSubscriptions:  return QStringLiteral("narysčių sudarymas ir užbaigimas");
    case Permission::ViewAllSubscriptions: return QStringLiteral("visų narysčių peržiūra");
    case Permission::ViewOwnSubscriptions: return QStringLiteral("savo narysčių peržiūra");
    case Permission::EditOwnProfile:       return QStringLiteral("savo duomenų keitimas");
    case Permission::ViewReports:          return QStringLiteral("ataskaitos");
    case Permission::ViewAudit:            return QStringLiteral("audito žurnalas");
    }
    return {};
}

class UserAccount
{
public:
    virtual ~UserAccount() = default;

    int id() const { return m_id; }
    void setId(int id) { m_id = id; }

    const QString& username() const { return m_username; }
    void setUsername(const QString& username);

    const QString& passwordHash() const { return m_passwordHash; }
    const QString& passwordSalt() const { return m_passwordSalt; }
    void setPassword(const QString& hash, const QString& salt);

    bool isActive() const { return m_isActive; }
    void setActive(bool active) { m_isActive = active; }

    virtual Role role() const = 0;
    virtual bool can(Permission permission) const = 0;
    virtual std::unique_ptr<UserAccount> clone() const = 0;

    QString roleDisplayName() const { return displayName(role()); }

    virtual int linkedMemberId() const { return 0; }

    void requirePermission(Permission permission) const;

protected:
    UserAccount(int id, const QString& username, const QString& passwordHash,
                const QString& passwordSalt, bool isActive);
    UserAccount(const UserAccount&) = default;
    UserAccount& operator=(const UserAccount&) = default;

private:
    int m_id = 0;
    QString m_username;
    QString m_passwordHash;
    QString m_passwordSalt;
    bool m_isActive = true;
};

class Administrator : public UserAccount
{
public:
    Administrator(int id, const QString& username, const QString& passwordHash,
         const QString& passwordSalt, bool isActive = true);

    Role role() const override { return Role::Administrator; }
    bool can(Permission permission) const override;
    std::unique_ptr<UserAccount> clone() const override;
};

class Manager : public UserAccount
{
public:
    Manager(int id, const QString& username, const QString& passwordHash,
         const QString& passwordSalt, bool isActive = true);

    Role role() const override { return Role::Manager; }
    bool can(Permission permission) const override;
    std::unique_ptr<UserAccount> clone() const override;
};

class MemberAccount : public UserAccount
{
public:
    MemberAccount(int id, const QString& username, const QString& passwordHash,
                  const QString& passwordSalt, int memberId, bool isActive = true);

    int memberId() const { return m_memberId; }
    void setMemberId(int memberId);
    int linkedMemberId() const override { return m_memberId; }

    Role role() const override { return Role::Member; }
    bool can(Permission permission) const override;
    std::unique_ptr<UserAccount> clone() const override;

private:
    int m_memberId = 0;
};

class UserFactory
{
public:
    static std::unique_ptr<UserAccount> create(Role role, int id, const QString& username,
                                               const QString& passwordHash,
                                               const QString& passwordSalt,
                                               bool isActive = true, int memberId = 0);
};
