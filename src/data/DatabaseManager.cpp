#include "data/DatabaseManager.h"

#include <QFile>

DatabaseManager::DatabaseManager(const QString& connectionName)
    : m_connectionName(connectionName)
{
}

DatabaseManager::~DatabaseManager()
{
    {
        QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
        if (db.isOpen())
            db.close();
    }
    QSqlDatabase::removeDatabase(m_connectionName);
}

void DatabaseManager::open(const QString& filePath)
{
    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE")))
        throw DatabaseException(QStringLiteral("Nerasta SQLite tvarkyklė (qsqlite). Patikrinkite Qt diegimą."),
                                QStringLiteral("QSQLITE driver not available"));

    QSqlDatabase db = QSqlDatabase::contains(m_connectionName)
                          ? QSqlDatabase::database(m_connectionName, false)
                          : QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    db.setDatabaseName(filePath);
    if (!db.open())
        throw translate(db.lastError(), QStringLiteral("DB atidarymas"));

    QSqlQuery pragma(db);
    if (!pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON")))
        throw translate(pragma.lastError(), QStringLiteral("PRAGMA foreign_keys"));
}

bool DatabaseManager::isOpen() const
{
    return QSqlDatabase::contains(m_connectionName) && database().isOpen();
}

QSqlDatabase DatabaseManager::database() const
{
    return QSqlDatabase::database(m_connectionName, false);
}

void DatabaseManager::initializeIfEmpty(bool withSeed)
{
    if (database().tables().contains(QStringLiteral("Users")))
        return;

    TransactionGuard transaction(*this);
    runScript(QStringLiteral(":/sql/schema.sql"));
    if (withSeed)
        runScript(QStringLiteral(":/sql/seed.sql"));
    transaction.commit();
}

void DatabaseManager::runScript(const QString& resourcePath)
{
    QFile file(resourcePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        throw DatabaseException(QStringLiteral("Nepavyko atidaryti SQL failo %1.").arg(resourcePath),
                                file.errorString());

    const QStringList statements = splitSqlScript(QString::fromUtf8(file.readAll()));

    QSqlQuery query(database());
    for (const QString& statement : statements) {
        if (!query.exec(statement))
            throw translate(query.lastError(), QStringLiteral("%1: %2").arg(resourcePath, statement.left(80)));
    }
}

QStringList DatabaseManager::splitSqlScript(const QString& script)
{
    QStringList statements;
    QString current;
    bool insideTrigger = false;

    const QStringList lines = script.split(QLatin1Char('\n'));
    for (const QString& rawLine : lines) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1String("--")))
            continue;

        if (current.isEmpty() && line.startsWith(QLatin1String("CREATE TRIGGER"), Qt::CaseInsensitive))
            insideTrigger = true;

        current += rawLine + QLatin1Char('\n');

        const bool statementEnds = insideTrigger
                                       ? line.compare(QLatin1String("END;"), Qt::CaseInsensitive) == 0
                                       : line.endsWith(QLatin1Char(';'));
        if (statementEnds) {
            statements << current.trimmed();
            current.clear();
            insideTrigger = false;
        }
    }
    if (!current.trimmed().isEmpty())
        statements << current.trimmed();
    return statements;
}

QSqlQuery DatabaseManager::prepare(const QString& sql) const
{
    QSqlQuery query(database());
    if (!query.prepare(sql))
        throw translate(query.lastError(), QStringLiteral("Užklausos paruošimas"));
    return query;
}

void DatabaseManager::exec(QSqlQuery& query, const QString& context) const
{
    if (!query.exec())
        throw translate(query.lastError(), context);
}

void DatabaseManager::begin()
{
    if (m_transactionDepth == 0) {
        if (!database().transaction())
            throw translate(database().lastError(), QStringLiteral("Transakcijos pradžia"));
        m_rollbackOnly = false;
    }
    ++m_transactionDepth;
}

void DatabaseManager::commit()
{
    if (m_transactionDepth == 0)
        return;
    --m_transactionDepth;
    if (m_transactionDepth > 0)
        return;

    if (m_rollbackOnly) {
        database().rollback();
        throw DatabaseException(QStringLiteral("Veiksmas atšauktas dėl ankstesnės klaidos."),
                                QStringLiteral("commit after inner rollback"));
    }
    if (!database().commit())
        throw translate(database().lastError(), QStringLiteral("Transakcijos patvirtinimas"));
}

void DatabaseManager::rollback()
{
    if (m_transactionDepth == 0)
        return;
    --m_transactionDepth;
    if (m_transactionDepth > 0) {
        m_rollbackOnly = true;
        return;
    }
    database().rollback();
    m_rollbackOnly = false;
}

DatabaseException DatabaseManager::translate(const QSqlError& error, const QString& context)
{
    const QString technical = QStringLiteral("%1: %2").arg(context, error.text());
    const QString text = error.text();

    struct Rule { const char* fragment; const char* message; };
    static const Rule rules[] = {
        { "OVERLAP",                                  "Narys jau turi aktyvią narystę šiam laikotarpiui." },
        { "UNIQUE constraint failed: Members.Email",  "Toks el. paštas jau užregistruotas." },
        { "UNIQUE constraint failed: Users.Username", "Toks prisijungimo vardas jau užimtas." },
        { "UNIQUE constraint failed: Users.MemberId", "Šis narys jau turi prisijungimo paskyrą." },
        { "UNIQUE constraint failed: MembershipPlans.Name", "Planas tokiu pavadinimu jau yra." },
        { "UNIQUE constraint failed: Services.Name",  "Paslauga tokiu pavadinimu jau yra." },
        { "UNIQUE constraint failed: SubscriptionServices", "Ta pati paslauga į narystę įtraukta du kartus." },
        { "FOREIGN KEY constraint failed",
          "Įrašas susietas su kitais duomenimis (pvz. narystėmis), todėl jo ištrinti ar pakeisti negalima." },
        { "CHECK constraint failed",                  "Duomenys neatitinka duomenų bazės taisyklių." },
        { "database is locked",                       "Duomenų bazė užimta. Pabandykite dar kartą." },
    };

    for (const Rule& rule : rules) {
        if (text.contains(QLatin1String(rule.fragment), Qt::CaseInsensitive))
            return DatabaseException(QString::fromUtf8(rule.message), technical);
    }
    return DatabaseException(QStringLiteral("Duomenų bazės klaida (%1).").arg(context), technical);
}
