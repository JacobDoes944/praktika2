#pragma once

#include "data/Repositories.h"
#include "domain/Core.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QString>
#include <QStringList>

class DatabaseManager : public ITransactionManager
{
public:
    explicit DatabaseManager(const QString& connectionName = QStringLiteral("sportoklubas"));
    ~DatabaseManager() override;

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    void open(const QString& filePath);
    bool isOpen() const;

    void initializeIfEmpty(bool withSeed = true);
    void runScript(const QString& resourcePath);

    QSqlDatabase database() const;

    QSqlQuery prepare(const QString& sql) const;
    void exec(QSqlQuery& query, const QString& context) const;

    void begin() override;
    void commit() override;
    void rollback() override;

    static DatabaseException translate(const QSqlError& error, const QString& context);
    static QStringList splitSqlScript(const QString& script);

private:
    QString m_connectionName;
    int m_transactionDepth = 0;
    bool m_rollbackOnly = false;
};
