#ifndef APPLICATION_PORTS_TRANSFER_LOG_REPOSITORY_HPP
#define APPLICATION_PORTS_TRANSFER_LOG_REPOSITORY_HPP

#include <QList>
#include <QString>

#include "application/transfer_types.hpp"

namespace Application {

class TransferLogRepository
{
public:
    virtual ~TransferLogRepository() = default;

    virtual bool initialize(QString *errorMessage) = 0;
    virtual bool save(const TransferHistoryEntry &entry, QString *errorMessage) = 0;
    virtual QList<TransferHistoryEntry> loadRecent(int limit, QString *errorMessage) = 0;
};

} // namespace Application

#endif // APPLICATION_PORTS_TRANSFER_LOG_REPOSITORY_HPP
