#include "infrastructure/tcp_transfer_connection.hpp"

#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaObject>

#include <stdexcept>

namespace Infrastructure {

TcpTransferConnection::TcpTransferConnection(const Domain::Peer &localPeer,
                                             const QString &remoteHost,
                                             quint16 remotePort,
                                             const QString &filePath,
                                             QObject *parent)
    : QObject(parent)
    , m_mode(Mode::Outgoing)
    , m_localPeer(localPeer)
    , m_remotePeer(Domain::Peer::create(QStringLiteral("%1:%2").arg(remoteHost).arg(remotePort)))
    , m_peerHost(remoteHost.trimmed())
    , m_peerPort(remotePort)
{
    const QFileInfo fileInfo(filePath);
    if (!fileInfo.exists() || !fileInfo.isFile()) {
        throw std::runtime_error("Selected file does not exist.");
    }

    m_file = Domain::File::create(fileInfo.fileName(), static_cast<quint64>(fileInfo.size()));
    m_session = Domain::TransferSession::createOutgoing(
        m_localPeer.m_id, m_remotePeer.m_id, m_file.m_id);
    m_localPath = fileInfo.absoluteFilePath();
    m_startedAt = QDateTime::currentDateTimeUtc();
    m_metadataReady = true;
    m_statusText = "Connecting";

    m_fileHandle.setFileName(m_localPath);
    if (!m_fileHandle.open(QIODevice::ReadOnly)) {
        throw std::runtime_error("Failed to open selected file.");
    }

    setupSocket(new QTcpSocket(this));
}

TcpTransferConnection::TcpTransferConnection(const Domain::Peer &localPeer,
                                             QTcpSocket *socket,
                                             const QString &downloadDirectory,
                                             QObject *parent)
    : QObject(parent)
    , m_mode(Mode::Incoming)
    , m_localPeer(localPeer)
    , m_downloadDirectory(downloadDirectory)
    , m_peerHost(socket->peerAddress().toString())
    , m_peerPort(socket->peerPort())
    , m_statusText("Negotiating")
{
    setupSocket(socket);

    if (m_socket != nullptr && m_socket->bytesAvailable() > 0) {
        QMetaObject::invokeMethod(this, &TcpTransferConnection::handleReadyRead, Qt::QueuedConnection);
    }
}

QString TcpTransferConnection::transferId() const
{
    return m_session.m_id.toString(QUuid::WithoutBraces);
}

QString TcpTransferConnection::directionText() const
{
    return m_mode == Mode::Outgoing ? "Outgoing" : "Incoming";
}

QString TcpTransferConnection::statusText() const
{
    return m_statusText;
}

QString TcpTransferConnection::peerHost() const
{
    return m_peerHost;
}

quint16 TcpTransferConnection::peerPort() const
{
    return m_peerPort;
}

QString TcpTransferConnection::peerName() const
{
    return m_remotePeer.m_displayName;
}

QString TcpTransferConnection::fileName() const
{
    return m_file.m_name;
}

QString TcpTransferConnection::localPath() const
{
    return m_localPath;
}

qint64 TcpTransferConnection::totalBytes() const
{
    return static_cast<qint64>(m_file.m_sizeBytes);
}

qint64 TcpTransferConnection::transferredBytes() const
{
    return static_cast<qint64>(m_session.m_transferredBytes);
}

int TcpTransferConnection::progressPercent() const
{
    return m_session.progressPercent(m_file.m_sizeBytes);
}

QString TcpTransferConnection::errorString() const
{
    return m_errorString;
}

QDateTime TcpTransferConnection::startedAt() const
{
    return m_startedAt;
}

QDateTime TcpTransferConnection::finishedAt() const
{
    return m_finishedAt;
}

bool TcpTransferConnection::hasMetadata() const
{
    return m_metadataReady;
}

bool TcpTransferConnection::isFinished() const
{
    return m_finalSignalSent;
}

void TcpTransferConnection::begin()
{
    if (m_mode != Mode::Outgoing || m_socket == nullptr) {
        return;
    }

    m_socket->connectToHost(m_peerHost, m_peerPort);
}

void TcpTransferConnection::handleConnected()
{
    if (m_mode != Mode::Outgoing || m_socket == nullptr) {
        return;
    }

    if (m_session.m_status == Domain::TransferStatus::Pending) {
        m_session.start();
    }

    m_statusText = "Sending";
    emit progressChanged();

    sendOutgoingHeader();
    pumpOutgoing();
}

void TcpTransferConnection::handleReadyRead()
{
    if (m_socket == nullptr) {
        return;
    }

    if (m_mode == Mode::Outgoing) {
        if (!m_waitingForAck) {
            return;
        }

        m_ackBuffer.append(m_socket->readAll());
        processOutgoingAck();
        return;
    }

    if (!m_metadataReady) {
        m_headerBuffer.append(m_socket->readAll());
        const int newlineIndex = m_headerBuffer.indexOf('\n');
        if (newlineIndex < 0) {
            return;
        }

        const QByteArray headerLine = m_headerBuffer.left(newlineIndex).trimmed();
        const QByteArray remainingData = m_headerBuffer.mid(newlineIndex + 1);
        m_headerBuffer.clear();

        parseIncomingHeader(headerLine);
        if (!m_metadataReady) {
            return;
        }

        processIncomingPayload(remainingData);
        return;
    }

    processIncomingPayload();
}

void TcpTransferConnection::handleBytesWritten(qint64 bytesWritten)
{
    Q_UNUSED(bytesWritten);

    if (m_socket == nullptr) {
        return;
    }

    if (m_mode == Mode::Outgoing) {
        pumpOutgoing();
        return;
    }

    if (m_successPendingDisconnect && m_socket->bytesToWrite() == 0) {
        m_socket->disconnectFromHost();
    }
}

void TcpTransferConnection::handleDisconnected()
{
    if (m_finalSignalSent) {
        return;
    }

    if (m_successPendingDisconnect) {
        finishSuccess();
        return;
    }

    if (m_mode == Mode::Outgoing && m_waitingForAck) {
        finishFailure("Connection closed before acknowledgement.");
        return;
    }

    if (m_mode == Mode::Incoming && m_metadataReady
        && m_session.m_transferredBytes == m_file.m_sizeBytes) {
        finishSuccess();
        return;
    }

    finishFailure("Connection closed unexpectedly.");
}

void TcpTransferConnection::handleSocketError(QAbstractSocket::SocketError socketError)
{
    Q_UNUSED(socketError);

    if (m_socket == nullptr || m_finalSignalSent) {
        return;
    }

    finishFailure(m_socket->errorString());
}

void TcpTransferConnection::setupSocket(QTcpSocket *socket)
{
    socket->setParent(this);
    m_socket = socket;

    connect(m_socket, &QTcpSocket::connected, this, &TcpTransferConnection::handleConnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &TcpTransferConnection::handleReadyRead);
    connect(m_socket, &QTcpSocket::bytesWritten, this, &TcpTransferConnection::handleBytesWritten);
    connect(m_socket, &QTcpSocket::disconnected, this, &TcpTransferConnection::handleDisconnected);
    connect(
        m_socket,
        &QTcpSocket::errorOccurred,
        this,
        &TcpTransferConnection::handleSocketError);
}

void TcpTransferConnection::parseIncomingHeader(const QByteArray &line)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(line, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        finishFailure("Invalid transfer header.");
        return;
    }

    const QJsonObject object = document.object();
    const QString peerIdText = object.value("peerId").toString().trimmed();
    const QString peerName = object.value("peerName").toString().trimmed();
    const QString fileIdText = object.value("fileId").toString().trimmed();
    const QString fileName = object.value("fileName").toString().trimmed();
    const qint64 fileSize = object.value("fileSize").toInteger(-1);
    const qint64 chunkSize = object.value("chunkSize").toInteger(
        static_cast<qint64>(Domain::TransferSession::DefaultChunkSizeBytes));

    const QUuid peerId(peerIdText);
    const QUuid fileId(fileIdText);

    if (peerId.isNull() || fileId.isNull() || fileName.isEmpty() || fileSize < 0 || chunkSize <= 0) {
        finishFailure("Transfer header is missing required fields.");
        return;
    }

    try {
        m_remotePeer = Domain::Peer(peerId, peerName.isEmpty() ? m_peerHost : peerName);
        m_file = Domain::File(fileId, fileName, static_cast<quint64>(fileSize));
        m_session = Domain::TransferSession::createIncoming(
            m_localPeer.m_id,
            m_remotePeer.m_id,
            m_file.m_id,
            static_cast<quint64>(chunkSize));
    } catch (const std::exception &exception) {
        finishFailure(exception.what());
        return;
    }

    m_localPath = makeUniqueTargetPath(m_file.m_name);
    m_fileHandle.setFileName(m_localPath);
    if (!m_fileHandle.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        finishFailure("Failed to open destination file.");
        return;
    }

    m_startedAt = QDateTime::currentDateTimeUtc();
    m_session.start();
    m_statusText = "Receiving";
    m_metadataReady = true;

    emit metadataReady();
    emit progressChanged();

    if (m_file.m_sizeBytes == 0) {
        finalizeIncomingIfComplete();
    }
}

void TcpTransferConnection::processIncomingPayload(QByteArray data)
{
    if (m_socket == nullptr || !m_metadataReady || m_mode != Mode::Incoming) {
        return;
    }

    if (data.isEmpty()) {
        data = m_socket->readAll();
    } else {
        data.append(m_socket->readAll());
    }

    if (data.isEmpty()) {
        return;
    }

    const qint64 written = m_fileHandle.write(data);
    if (written != data.size()) {
        finishFailure("Failed to write received data to file.");
        return;
    }

    m_session.m_transferredBytes += static_cast<quint64>(written);
    if (m_session.m_transferredBytes > m_file.m_sizeBytes) {
        finishFailure("Received more bytes than expected.");
        return;
    }

    m_statusText = "Receiving";
    emit progressChanged();

    finalizeIncomingIfComplete();
}

void TcpTransferConnection::processOutgoingAck()
{
    const int newlineIndex = m_ackBuffer.indexOf('\n');
    if (newlineIndex < 0) {
        return;
    }

    const QByteArray ackLine = m_ackBuffer.left(newlineIndex).trimmed();
    m_ackBuffer.remove(0, newlineIndex + 1);

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(ackLine, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        finishFailure("Invalid acknowledgement from receiver.");
        return;
    }

    const QJsonObject object = document.object();
    const QString status = object.value("status").toString().trimmed().toLower();
    if (status != "ok") {
        const QString reason = object.value("message").toString().trimmed();
        finishFailure(reason.isEmpty() ? "Receiver rejected transfer." : reason);
        return;
    }

    finishSuccess();
}

void TcpTransferConnection::sendOutgoingHeader()
{
    if (m_socket == nullptr) {
        return;
    }

    const qint64 written = m_socket->write(buildHeader());
    if (written <= 0) {
        finishFailure("Failed to send transfer header.");
    }
}

void TcpTransferConnection::pumpOutgoing()
{
    if (m_mode != Mode::Outgoing || m_socket == nullptr || m_waitingForAck) {
        return;
    }

    while (m_socket->bytesToWrite() < 512 * 1024
           && m_session.hasMoreChunks(m_file.m_sizeBytes)) {
        const Domain::Chunk chunk = m_session.nextChunk(m_file.m_sizeBytes);
        const QByteArray payload = m_fileHandle.read(static_cast<qint64>(chunk.m_sizeBytes));
        if (payload.size() != static_cast<qint64>(chunk.m_sizeBytes)) {
            finishFailure("Failed to read file chunk.");
            return;
        }

        const qint64 queued = m_socket->write(payload);
        if (queued != payload.size()) {
            finishFailure("Failed to queue file chunk to socket.");
            return;
        }

        m_session.m_transferredBytes += chunk.m_sizeBytes;
        m_statusText = "Sending";
        emit progressChanged();
    }

    if (!m_session.hasMoreChunks(m_file.m_sizeBytes) && m_socket->bytesToWrite() == 0) {
        m_waitingForAck = true;
        m_statusText = "Waiting for acknowledgement";
        emit progressChanged();
    }
}

void TcpTransferConnection::finalizeIncomingIfComplete()
{
    if (m_mode != Mode::Incoming || !m_metadataReady || m_file.m_sizeBytes != m_session.m_transferredBytes) {
        return;
    }

    if (m_fileHandle.isOpen()) {
        m_fileHandle.flush();
        m_fileHandle.close();
    }

    if (m_session.m_status != Domain::TransferStatus::Completed) {
        m_session.complete(m_file.m_sizeBytes);
    }

    m_statusText = "Completed";
    emit progressChanged();

    sendAckAndClose();
}

void TcpTransferConnection::sendAckAndClose()
{
    if (m_socket == nullptr) {
        finishSuccess();
        return;
    }

    const QJsonObject object{
        {"status", "ok"},
        {"transferId", transferId()},
    };
    const QByteArray ack = QJsonDocument(object).toJson(QJsonDocument::Compact) + '\n';

    const qint64 written = m_socket->write(ack);
    if (written != ack.size()) {
        finishFailure("Failed to send acknowledgement.");
        return;
    }

    m_successPendingDisconnect = true;
    if (m_socket->bytesToWrite() == 0) {
        m_socket->disconnectFromHost();
    }
}

void TcpTransferConnection::finishSuccess()
{
    if (m_finalSignalSent) {
        return;
    }

    if (m_mode == Mode::Outgoing && m_session.m_status != Domain::TransferStatus::Completed) {
        m_session.complete(m_file.m_sizeBytes);
    }

    m_statusText = "Completed";
    m_finishedAt = QDateTime::currentDateTimeUtc();
    m_finalSignalSent = true;

    emit progressChanged();
    emit finished();

    if (m_fileHandle.isOpen()) {
        m_fileHandle.close();
    }

    if (m_socket != nullptr && m_socket->state() != QAbstractSocket::UnconnectedState) {
        m_socket->disconnectFromHost();
    }

    deleteLater();
}

void TcpTransferConnection::finishFailure(const QString &errorMessage)
{
    if (m_finalSignalSent) {
        return;
    }

    m_errorString = errorMessage.trimmed();
    if (m_errorString.isEmpty()) {
        m_errorString = "Unknown transfer error.";
    }

    if (!m_session.isFinished()) {
        m_session.fail();
    }

    m_statusText = "Failed";
    m_finishedAt = QDateTime::currentDateTimeUtc();
    m_finalSignalSent = true;

    if (m_fileHandle.isOpen()) {
        m_fileHandle.close();
    }

    emit progressChanged();
    emit failed();

    if (m_socket != nullptr) {
        m_socket->abort();
    }

    deleteLater();
}

QByteArray TcpTransferConnection::buildHeader() const
{
    const QJsonObject object{
        {"peerId", m_localPeer.m_id.toString(QUuid::WithoutBraces)},
        {"peerName", m_localPeer.m_displayName},
        {"fileId", m_file.m_id.toString(QUuid::WithoutBraces)},
        {"fileName", m_file.m_name},
        {"fileSize", static_cast<qint64>(m_file.m_sizeBytes)},
        {"chunkSize", static_cast<qint64>(m_session.m_chunkSizeBytes)},
    };

    return QJsonDocument(object).toJson(QJsonDocument::Compact) + '\n';
}

QString TcpTransferConnection::makeUniqueTargetPath(const QString &fileName) const
{
    QDir directory(m_downloadDirectory);
    if (!directory.exists()) {
        directory.mkpath(".");
    }

    const QFileInfo fileInfo(fileName);
    const QString baseName = fileInfo.completeBaseName();
    const QString suffix = fileInfo.suffix();

    QString candidate = fileName;
    int counter = 1;
    while (QFile::exists(directory.filePath(candidate))) {
        if (suffix.isEmpty()) {
            candidate = QStringLiteral("%1 (%2)").arg(baseName).arg(counter);
        } else {
            candidate = QStringLiteral("%1 (%2).%3").arg(baseName).arg(counter).arg(suffix);
        }
        ++counter;
    }

    return directory.filePath(candidate);
}

} // namespace Infrastructure
