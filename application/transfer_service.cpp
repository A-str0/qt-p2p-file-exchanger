#include "application/transfer_service.hpp"

#include <QFileInfo>

#include "infrastructure/tcp_transfer_connection.hpp"
#include "infrastructure/tcp_transfer_server.hpp"

namespace Application {

TransferService::TransferService(const QString &downloadDirectory,
                                 const QString &localPeerName,
                                 TransferLogRepository *repository,
                                 QObject *parent)
    : QObject(parent)
    , m_localPeer(Domain::Peer::create(localPeerName))
    , m_downloadDirectory(downloadDirectory)
    , m_repository(repository)
    , m_server(new Infrastructure::TcpTransferServer(m_localPeer, downloadDirectory, this))
{
    connect(
        m_server,
        &Infrastructure::TcpTransferServer::incomingConnection,
        this,
        &TransferService::onIncomingConnection);

    if (m_repository != nullptr) {
        QString errorMessage;
        if (!m_repository->initialize(&errorMessage)) {
            setErrorMessage(QStringLiteral("Database init failed: %1").arg(errorMessage));
        } else {
            reloadHistory();
        }
    }

    setStatusMessage(QStringLiteral("Download directory: %1").arg(m_downloadDirectory));
}

QVariantList TransferService::activeTransfers() const
{
    QVariantList list;
    QList<ActiveTransfer> values = m_activeTransfers.values();
    std::sort(values.begin(), values.end(), [](const ActiveTransfer &left, const ActiveTransfer &right) {
        return left.startedAt > right.startedAt;
    });

    for (const ActiveTransfer &transfer : values) {
        list.append(toMap(transfer));
    }

    return list;
}

QVariantList TransferService::historyEntries() const
{
    QVariantList list;
    for (const TransferHistoryEntry &entry : m_historyEntries) {
        list.append(toMap(entry));
    }
    return list;
}

QString TransferService::statusMessage() const
{
    return m_statusMessage;
}

QString TransferService::errorMessage() const
{
    return m_errorMessage;
}

bool TransferService::listening() const
{
    return m_server->isListening();
}

int TransferService::listeningPort() const
{
    return static_cast<int>(m_server->serverPort());
}

QString TransferService::downloadDirectory() const
{
    return m_downloadDirectory;
}

bool TransferService::startListening(quint16 port)
{
    clearErrorMessage();

    if (port == 0) {
        setErrorMessage("Invalid listening port.");
        return false;
    }

    QString errorMessage;
    if (!m_server->startListening(port, &errorMessage)) {
        setErrorMessage(QStringLiteral("Failed to start server: %1").arg(errorMessage));
        return false;
    }

    setStatusMessage(QStringLiteral("Listening on port %1").arg(m_server->serverPort()));
    emit listeningChanged();
    return true;
}

void TransferService::sendFile(const QString &host, quint16 port, const QString &filePath)
{
    clearErrorMessage();

    const QString trimmedHost = host.trimmed();
    const QString trimmedPath = filePath.trimmed();

    if (trimmedHost.isEmpty()) {
        setErrorMessage("Remote host is required.");
        return;
    }

    if (port == 0) {
        setErrorMessage("Invalid remote port.");
        return;
    }

    const QFileInfo fileInfo(trimmedPath);
    if (!fileInfo.exists() || !fileInfo.isFile()) {
        setErrorMessage("Selected file does not exist.");
        return;
    }

    try {
        auto *connection
            = new Infrastructure::TcpTransferConnection(m_localPeer, trimmedHost, port, trimmedPath, this);
        attachConnection(connection, true);
        connection->begin();
        setStatusMessage(QStringLiteral("Sending %1 to %2:%3")
                             .arg(fileInfo.fileName())
                             .arg(trimmedHost)
                             .arg(port));
    } catch (const std::exception &exception) {
        setErrorMessage(exception.what());
    }
}

void TransferService::reloadHistory()
{
    if (m_repository == nullptr) {
        m_historyEntries.clear();
        emit historyEntriesChanged();
        return;
    }

    QString errorMessage;
    const QList<TransferHistoryEntry> entries = m_repository->loadRecent(100, &errorMessage);
    if (!errorMessage.isEmpty()) {
        setErrorMessage(QStringLiteral("Failed to load history: %1").arg(errorMessage));
    }

    m_historyEntries = entries;
    emit historyEntriesChanged();
}

void TransferService::clearErrorMessage()
{
    setErrorMessage({});
}

void TransferService::onIncomingConnection(Infrastructure::TcpTransferConnection *connection)
{
    attachConnection(connection, false);
    setStatusMessage(QStringLiteral("Incoming connection from %1:%2")
                         .arg(connection->peerHost())
                         .arg(connection->peerPort()));
}

void TransferService::onConnectionMetadataReady()
{
    auto *connection = qobject_cast<Infrastructure::TcpTransferConnection *>(sender());
    if (connection == nullptr) {
        return;
    }

    upsertActiveTransfer(connection);
    setStatusMessage(QStringLiteral("%1 transfer started: %2")
                         .arg(connection->directionText())
                         .arg(connection->fileName()));
}

void TransferService::onConnectionProgressChanged()
{
    auto *connection = qobject_cast<Infrastructure::TcpTransferConnection *>(sender());
    if (connection == nullptr || !connection->hasMetadata()) {
        return;
    }

    upsertActiveTransfer(connection);
}

void TransferService::onConnectionFinished()
{
    auto *connection = qobject_cast<Infrastructure::TcpTransferConnection *>(sender());
    if (connection == nullptr) {
        return;
    }

    upsertActiveTransfer(connection);
    appendHistoryEntry(connection);
    removeActiveTransfer(connection->transferId());
    setStatusMessage(QStringLiteral("%1 completed: %2")
                         .arg(connection->directionText())
                         .arg(connection->fileName()));
}

void TransferService::onConnectionFailed()
{
    auto *connection = qobject_cast<Infrastructure::TcpTransferConnection *>(sender());
    if (connection == nullptr) {
        return;
    }

    upsertActiveTransfer(connection);
    appendHistoryEntry(connection);
    removeActiveTransfer(connection->transferId());
    setErrorMessage(QStringLiteral("%1 failed: %2")
                        .arg(connection->directionText())
                        .arg(connection->errorString()));
}

void TransferService::attachConnection(Infrastructure::TcpTransferConnection *connection,
                                       bool addImmediately)
{
    connect(
        connection,
        &Infrastructure::TcpTransferConnection::metadataReady,
        this,
        &TransferService::onConnectionMetadataReady);
    connect(
        connection,
        &Infrastructure::TcpTransferConnection::progressChanged,
        this,
        &TransferService::onConnectionProgressChanged);
    connect(
        connection,
        &Infrastructure::TcpTransferConnection::finished,
        this,
        &TransferService::onConnectionFinished);
    connect(
        connection,
        &Infrastructure::TcpTransferConnection::failed,
        this,
        &TransferService::onConnectionFailed);

    if (addImmediately) {
        upsertActiveTransfer(connection);
    }
}

void TransferService::upsertActiveTransfer(Infrastructure::TcpTransferConnection *connection)
{
    ActiveTransfer transfer;
    transfer.transferId = connection->transferId();
    transfer.direction = connection->directionText();
    transfer.status = connection->statusText();
    transfer.peerHost = connection->peerHost();
    transfer.peerPort = connection->peerPort();
    transfer.peerName = connection->peerName();
    transfer.fileName = connection->fileName();
    transfer.localPath = connection->localPath();
    transfer.totalBytes = connection->totalBytes();
    transfer.transferredBytes = connection->transferredBytes();
    transfer.startedAt = connection->startedAt().isValid() ? connection->startedAt().toLocalTime()
                                                           : QDateTime::currentDateTime();
    transfer.errorMessage = connection->errorString();

    m_activeTransfers.insert(transfer.transferId, transfer);
    emit activeTransfersChanged();
}

void TransferService::removeActiveTransfer(const QString &transferId)
{
    if (m_activeTransfers.remove(transferId) > 0) {
        emit activeTransfersChanged();
    }
}

void TransferService::appendHistoryEntry(Infrastructure::TcpTransferConnection *connection)
{
    TransferHistoryEntry entry;
    entry.transferId = connection->transferId();
    entry.direction = connection->directionText();
    entry.status = connection->statusText();
    entry.peerHost = connection->peerHost();
    entry.peerPort = connection->peerPort();
    entry.peerName = connection->peerName();
    entry.fileName = connection->fileName();
    entry.localPath = connection->localPath();
    entry.fileSize = connection->totalBytes();
    entry.errorMessage = connection->errorString();
    entry.startedAt = connection->startedAt().toLocalTime();
    entry.finishedAt = connection->finishedAt().toLocalTime();

    m_historyEntries.prepend(entry);
    while (m_historyEntries.size() > 100) {
        m_historyEntries.removeLast();
    }

    emit historyEntriesChanged();

    if (m_repository != nullptr) {
        QString errorMessage;
        if (!m_repository->save(entry, &errorMessage)) {
            setErrorMessage(QStringLiteral("Failed to save history: %1").arg(errorMessage));
        }
    }
}

QVariantMap TransferService::toMap(const ActiveTransfer &transfer) const
{
    return QVariantMap{
        {"transferId", transfer.transferId},
        {"direction", transfer.direction},
        {"status", transfer.status},
        {"peerHost", transfer.peerHost},
        {"peerPort", transfer.peerPort},
        {"peerName", transfer.peerName},
        {"fileName", transfer.fileName},
        {"localPath", transfer.localPath},
        {"totalBytes", transfer.totalBytes},
        {"transferredBytes", transfer.transferredBytes},
        {"progressPercent",
         transfer.totalBytes <= 0
             ? (transfer.status == "Completed" ? 100 : 0)
             : static_cast<int>((transfer.transferredBytes * 100) / transfer.totalBytes)},
        {"startedAt", formatTimestamp(transfer.startedAt)},
        {"errorMessage", transfer.errorMessage},
    };
}

QVariantMap TransferService::toMap(const TransferHistoryEntry &entry) const
{
    return QVariantMap{
        {"transferId", entry.transferId},
        {"direction", entry.direction},
        {"status", entry.status},
        {"peerHost", entry.peerHost},
        {"peerPort", entry.peerPort},
        {"peerName", entry.peerName},
        {"fileName", entry.fileName},
        {"localPath", entry.localPath},
        {"fileSize", entry.fileSize},
        {"errorMessage", entry.errorMessage},
        {"startedAt", formatTimestamp(entry.startedAt)},
        {"finishedAt", formatTimestamp(entry.finishedAt)},
    };
}

QString TransferService::formatTimestamp(const QDateTime &timestamp) const
{
    if (!timestamp.isValid()) {
        return "-";
    }

    return timestamp.toLocalTime().toString("dd.MM.yyyy HH:mm:ss");
}

void TransferService::setStatusMessage(const QString &message)
{
    if (m_statusMessage == message) {
        return;
    }

    m_statusMessage = message;
    emit statusMessageChanged();
}

void TransferService::setErrorMessage(const QString &message)
{
    if (m_errorMessage == message) {
        return;
    }

    m_errorMessage = message;
    emit errorMessageChanged();
}

} // namespace Application
