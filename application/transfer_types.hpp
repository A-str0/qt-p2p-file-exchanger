#ifndef APPLICATION_TRANSFER_TYPES_HPP
#define APPLICATION_TRANSFER_TYPES_HPP

#include <QDateTime>
#include <QString>
#include <QtGlobal>

namespace Application {

struct ActiveTransfer
{
    QString transferId;
    QString direction;
    QString status;
    QString peerHost;
    quint16 peerPort = 0;
    QString peerName;
    QString fileName;
    QString localPath;
    qint64 totalBytes = 0;
    qint64 transferredBytes = 0;
    QDateTime startedAt;
    QString errorMessage;
};

struct TransferHistoryEntry
{
    QString transferId;
    QString direction;
    QString status;
    QString peerHost;
    quint16 peerPort = 0;
    QString peerName;
    QString fileName;
    QString localPath;
    qint64 fileSize = 0;
    QString errorMessage;
    QDateTime startedAt;
    QDateTime finishedAt;
};

} // namespace Application

#endif // APPLICATION_TRANSFER_TYPES_HPP
