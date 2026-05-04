#include "infrastructure/sql_transfer_log_repository.hpp"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace Infrastructure {

SqlTransferLogRepository::SqlTransferLogRepository(const DatabaseConfig &config)
    : m_config(config)
    , m_connectionName(QStringLiteral("transfer_log_%1").arg(quintptr(this)))
{
}

SqlTransferLogRepository::~SqlTransferLogRepository()
{
    {
        QSqlDatabase database = QSqlDatabase::database(m_connectionName, false);
        if (database.isValid() && database.isOpen()) {
            database.close();
        }
    }

    QSqlDatabase::removeDatabase(m_connectionName);
}

bool SqlTransferLogRepository::initialize(QString *errorMessage)
{
    if (!open(errorMessage)) {
        return false;
    }

    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    if (!query.exec(
            "CREATE TABLE IF NOT EXISTS transfer_log ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "transfer_id TEXT NOT NULL,"
            "direction TEXT NOT NULL,"
            "status TEXT NOT NULL,"
            "peer_host TEXT NOT NULL,"
            "peer_port INTEGER NOT NULL,"
            "peer_name TEXT,"
            "file_name TEXT NOT NULL,"
            "local_path TEXT NOT NULL,"
            "file_size INTEGER NOT NULL,"
            "error_message TEXT,"
            "started_at TEXT NOT NULL,"
            "finished_at TEXT NOT NULL"
            ")")) {
        if (errorMessage != nullptr) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    m_initialized = true;
    return true;
}

bool SqlTransferLogRepository::save(const Application::TransferHistoryEntry &entry,
                                    QString *errorMessage)
{
    if (!m_initialized && !initialize(errorMessage)) {
        return false;
    }

    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare(
        "INSERT INTO transfer_log ("
        "transfer_id, direction, status, peer_host, peer_port, peer_name, "
        "file_name, local_path, file_size, error_message, started_at, finished_at"
        ") VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)");

    query.addBindValue(entry.transferId);
    query.addBindValue(entry.direction);
    query.addBindValue(entry.status);
    query.addBindValue(entry.peerHost);
    query.addBindValue(entry.peerPort);
    query.addBindValue(entry.peerName);
    query.addBindValue(entry.fileName);
    query.addBindValue(entry.localPath);
    query.addBindValue(entry.fileSize);
    query.addBindValue(entry.errorMessage);
    query.addBindValue(entry.startedAt.toUTC().toString(Qt::ISODate));
    query.addBindValue(entry.finishedAt.toUTC().toString(Qt::ISODate));

    if (!query.exec()) {
        if (errorMessage != nullptr) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    return true;
}

QList<Application::TransferHistoryEntry> SqlTransferLogRepository::loadRecent(int limit,
                                                                              QString *errorMessage)
{
    QList<Application::TransferHistoryEntry> entries;

    if (!m_initialized && !initialize(errorMessage)) {
        return entries;
    }

    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare(
        "SELECT transfer_id, direction, status, peer_host, peer_port, peer_name, "
        "file_name, local_path, file_size, error_message, started_at, finished_at "
        "FROM transfer_log "
        "ORDER BY id DESC "
        "LIMIT ?");
    query.addBindValue(limit);

    if (!query.exec()) {
        if (errorMessage != nullptr) {
            *errorMessage = query.lastError().text();
        }
        return entries;
    }

    while (query.next()) {
        Application::TransferHistoryEntry entry;
        entry.transferId = query.value(0).toString();
        entry.direction = query.value(1).toString();
        entry.status = query.value(2).toString();
        entry.peerHost = query.value(3).toString();
        entry.peerPort = static_cast<quint16>(query.value(4).toUInt());
        entry.peerName = query.value(5).toString();
        entry.fileName = query.value(6).toString();
        entry.localPath = query.value(7).toString();
        entry.fileSize = query.value(8).toLongLong();
        entry.errorMessage = query.value(9).toString();
        entry.startedAt = QDateTime::fromString(query.value(10).toString(), Qt::ISODate).toLocalTime();
        entry.finishedAt = QDateTime::fromString(query.value(11).toString(), Qt::ISODate).toLocalTime();
        entries.append(entry);
    }

    return entries;
}

bool SqlTransferLogRepository::open(QString *errorMessage)
{
    QSqlDatabase database;
    if (QSqlDatabase::contains(m_connectionName)) {
        database = QSqlDatabase::database(m_connectionName);
    } else {
        database = QSqlDatabase::addDatabase(m_config.driver, m_connectionName);
        database.setDatabaseName(m_config.databaseName);
        if (!m_config.host.isEmpty()) {
            database.setHostName(m_config.host);
        }
        if (m_config.port > 0) {
            database.setPort(m_config.port);
        }
        if (!m_config.userName.isEmpty()) {
            database.setUserName(m_config.userName);
        }
        if (!m_config.password.isEmpty()) {
            database.setPassword(m_config.password);
        }
    }

    if (database.isOpen()) {
        return true;
    }

    if (!database.open()) {
        if (errorMessage != nullptr) {
            *errorMessage = database.lastError().text();
        }
        return false;
    }

    return true;
}

} // namespace Infrastructure
