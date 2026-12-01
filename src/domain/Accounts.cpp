#include "domain/Accounts.h"
#include "domain/Core.h"


UserAccount::UserAccount(int id, const QString& username, const QString& passwordHash,
                         const QString& passwordSalt, bool isActive)
    : m_id(id)
    , m_isActive(isActive)
{
    setUsername(username);
    setPassword(passwordHash, passwordSalt);
}

void UserAccount::setUsername(const QString& username)
{
    if (!Validation::isValidUsername(username))
        throw ValidationException(QStringLiteral(
            "Prisijungimo vardas turi būti 3–30 simbolių: raidės, skaičiai, „_“ arba „.“."));
    m_username = username;
}

void UserAccount::setPassword(const QString& hash, const QString& salt)
{
    if (hash.isEmpty() || salt.isEmpty())
        throw ValidationException(QStringLiteral("Slaptažodžio maiša ir druska negali būti tuščios."));
    m_passwordHash = hash;
    m_passwordSalt = salt;
}

void UserAccount::requirePermission(Permission permission) const
{
    if (!m_isActive || !can(permission))
        throw PermissionDeniedException(
            QStringLiteral("Neturite teisės atlikti šio veiksmo (%1). Jūsų rolė: %2.")
                .arg(displayName(permission), roleDisplayName()));
}

Administrator::Administrator(int id, const QString& username, const QString& passwordHash,
                             const QString& passwordSalt, bool isActive)
    : UserAccount(id, username, passwordHash, passwordSalt, isActive)
{
}

bool Administrator::can(Permission permission) const
{
    switch (permission) {
    case Permission::ManageUsers:
    case Permission::ManageServices:
    case Permission::ViewMembers:
    case Permission::ViewAllSubscriptions:
    case Permission::ViewReports:
    case Permission::ViewAudit:
        return true;
    case Permission::EditServicePrices:
    case Permission::ManageMembers:
    case Permission::ManagePlans:
    case Permission::EditPlanPrices:
    case Permission::ManageSubscriptions:
    case Permission::ViewOwnSubscriptions:
    case Permission::EditOwnProfile:
        return false;
    }
    return false;
}

std::unique_ptr<UserAccount> Administrator::clone() const
{
    return std::make_unique<Administrator>(*this);
}

Manager::Manager(int id, const QString& username, const QString& passwordHash,
                 const QString& passwordSalt, bool isActive)
    : UserAccount(id, username, passwordHash, passwordSalt, isActive)
{
}

bool Manager::can(Permission permission) const
{
    switch (permission) {
    case Permission::EditServicePrices:
    case Permission::ViewMembers:
    case Permission::ManageMembers:
    case Permission::ManagePlans:
    case Permission::EditPlanPrices:
    case Permission::ManageSubscriptions:
    case Permission::ViewAllSubscriptions:
    case Permission::ViewReports:
        return true;
    case Permission::ManageUsers:
    case Permission::ManageServices:
    case Permission::ViewOwnSubscriptions:
    case Permission::EditOwnProfile:
    case Permission::ViewAudit:
        return false;
    }
    return false;
}

std::unique_ptr<UserAccount> Manager::clone() const
{
    return std::make_unique<Manager>(*this);
}

MemberAccount::MemberAccount(int id, const QString& username, const QString& passwordHash,
                             const QString& passwordSalt, int memberId, bool isActive)
    : UserAccount(id, username, passwordHash, passwordSalt, isActive)
{
    setMemberId(memberId);
}

void MemberAccount::setMemberId(int memberId)
{
    if (memberId <= 0)
        throw ValidationException(QStringLiteral("Nario paskyra turi būti susieta su nariu."));
    m_memberId = memberId;
}

bool MemberAccount::can(Permission permission) const
{
    switch (permission) {
    case Permission::ViewOwnSubscriptions:
    case Permission::EditOwnProfile:
        return true;
    case Permission::ManageUsers:
    case Permission::ManageServices:
    case Permission::EditServicePrices:
    case Permission::ViewMembers:
    case Permission::ManageMembers:
    case Permission::ManagePlans:
    case Permission::EditPlanPrices:
    case Permission::ManageSubscriptions:
    case Permission::ViewAllSubscriptions:
    case Permission::ViewReports:
    case Permission::ViewAudit:
        return false;
    }
    return false;
}

std::unique_ptr<UserAccount> MemberAccount::clone() const
{
    return std::make_unique<MemberAccount>(*this);
}

std::unique_ptr<UserAccount> UserFactory::create(Role role, int id, const QString& username,
                                                 const QString& passwordHash,
                                                 const QString& passwordSalt,
                                                 bool isActive, int memberId)
{
    switch (role) {
    case Role::Administrator:
        return std::make_unique<Administrator>(id, username, passwordHash, passwordSalt, isActive);
    case Role::Manager:
        return std::make_unique<Manager>(id, username, passwordHash, passwordSalt, isActive);
    case Role::Member:
        return std::make_unique<MemberAccount>(id, username, passwordHash, passwordSalt,
                                               memberId, isActive);
    }
    throw ValidationException(QStringLiteral("Nežinoma rolė."));
}
