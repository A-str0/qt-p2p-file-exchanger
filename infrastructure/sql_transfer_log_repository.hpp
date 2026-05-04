#ifndef INFRASTRUCTURE_SQL_TRANSFER_LOG_REPOSITORY_HPP
#define INFRASTRUCTURE_SQL_TRANSFER_LOG_REPOSITORY_HPP

#include <QString>

#include "application/ports/transfer_log_repository.hpp"
#include "infrastructure/app_config.hpp"

namespace Infrastructure {

class SqlTransferLogRepository final : public Application::TransferLogRepository
{
public:
    explicit SqlTransferLogRepository(const DatabaseConfig &config);
    ~SqlTransferLogRepository() override;

    bool initialize(QString *errorMessage) override;
    bool save(const Application::TransferHistoryEntry &entry, QString *errorMessage) override;
    QList<Application::TransferHistoryEntry> loadRecent(int limit, QString *errorMessage) override;

private:
    bool open(QString *errorMessage);

    DatabaseConfig m_config;
    QString m_connectionName;
    bool m_initialized = false;
};

} // namespace Infrastructure

#endif // INFRASTRUCTURE_SQL_TRANSFER_LOG_REPOSITORY_HPP
