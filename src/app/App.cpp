#include "app/App.h"
#include "domain/Core.h"

#include <QDir>
#include <QStandardPaths>

void Session::start(std::shared_ptr<UserAccount> user)
{
    if (!user)
        throw AuthenticationException(QStringLiteral("Naudotojas neprisijungęs."));
    m_user = std::move(user);
}

void Session::end()
{
    m_user.reset();
}

AppContext::AppContext(const QString& databasePath)
    : m_databasePath(databasePath)
    , m_db(QStringLiteral("sportoklubas"))
    , m_userRepo(m_db)
    , m_memberRepo(m_db)
    , m_planRepo(m_db)
    , m_serviceRepo(m_db)
    , m_subscriptionRepo(m_db)
    , m_auditRepo(m_db)
    , m_discount(2, 5.0)
    , m_audit(m_auditRepo)
    , m_auth(m_userRepo, m_memberRepo, m_hasher, m_db, m_audit)
    , m_users(m_userRepo, m_memberRepo, m_hasher, m_audit)
    , m_members(m_memberRepo, m_subscriptionRepo, m_userRepo, m_audit)
    , m_plans(m_planRepo, m_audit)
    , m_catalog(m_serviceRepo, m_audit)
    , m_subscriptions(m_subscriptionRepo, m_memberRepo, m_planRepo, m_serviceRepo, m_calculator, m_discount,
                      m_audit)
    , m_reports(m_subscriptionRepo, m_memberRepo, m_planRepo)
{
    m_db.open(m_databasePath);
    m_db.initializeIfEmpty(true);
}

QString AppContext::defaultDatabasePath()
{
    QString folder = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (folder.isEmpty())
        folder = QDir::currentPath();
    QDir().mkpath(folder);
    return QDir(folder).filePath(QStringLiteral("sportoklubas.db"));
}
