#ifndef INFRASTRUCTURE_TCP_TRANSFER_CONNECTION_HPP
#define INFRASTRUCTURE_TCP_TRANSFER_CONNECTION_HPP

#include <QDateTime>
#include <QFile>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QTcpSocket>
#include <QtGlobal>

#include "domain/file.hpp"
#include "domain/peer.hpp"
#include "domain/transfer_session.hpp"

namespace Infrastructure {

class TcpTransferConnection final : public QObject
{
    Q_OBJECT

public:
    TcpTransferConnection(const Domain::Peer &localPeer,
                          const QString &remoteHost,
                          quint16 remotePort,
                          const QString &filePath,
                          QObject *parent = nullptr);

    TcpTransferConnection(const Domain::Peer &localPeer,
                          QTcpSocket *socket,
                          const QString &downloadDirectory,
                          QObject *parent = nullptr);

    QString transferId() const;
    QString directionText() const;
    QString statusText() const;
    QString peerHost() const;
    quint16 peerPort() const;
    QString peerName() const;
    QString fileName() const;
    QString localPath() const;
    qint64 totalBytes() const;
    qint64 transferredBytes() const;
    int progressPercent() const;
    QString errorString() const;
    QDateTime startedAt() const;
    QDateTime finishedAt() const;
    bool hasMetadata() const;
    bool isFinished() const;

    void begin();

signals:
    void metadataReady();
    void progressChanged();
    void finished();
    void failed();

private slots:
    void handleConnected();
    void handleReadyRead();
    void handleBytesWritten(qint64 bytesWritten);
    void handleDisconnected();
    void handleSocketError(QAbstractSocket::SocketError socketError);

private:
    enum class Mode {
        Incoming,
        Outgoing
    };

    void setupSocket(QTcpSocket *socket);
    void parseIncomingHeader(const QByteArray &line);
    void processIncomingPayload(QByteArray data = {});
    void processOutgoingAck();
    void sendOutgoingHeader();
    void pumpOutgoing();
    void finalizeIncomingIfComplete();
    void sendAckAndClose();
    void finishSuccess();
    void finishFailure(const QString &errorMessage);
    QByteArray buildHeader() const;
    QString makeUniqueTargetPath(const QString &fileName) const;

    Mode m_mode = Mode::Incoming;
    Domain::Peer m_localPeer;
    Domain::Peer m_remotePeer;
    Domain::File m_file;
    Domain::TransferSession m_session;
    QPointer<QTcpSocket> m_socket;
    QFile m_fileHandle;
    QString m_downloadDirectory;
    QString m_localPath;
    QString m_peerHost;
    quint16 m_peerPort = 0;
    QString m_errorString;
    QString m_statusText = "Pending";
    QByteArray m_headerBuffer;
    QByteArray m_ackBuffer;
    QDateTime m_startedAt;
    QDateTime m_finishedAt;
    bool m_metadataReady = false;
    bool m_waitingForAck = false;
    bool m_successPendingDisconnect = false;
    bool m_finalSignalSent = false;
};

} // namespace Infrastructure

#endif // INFRASTRUCTURE_TCP_TRANSFER_CONNECTION_HPP
