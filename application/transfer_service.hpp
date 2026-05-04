#ifndef APPLICATION_TRANSFER_SERVICE_HPP
#define APPLICATION_TRANSFER_SERVICE_HPP

#include <QHash>
#include <QObject>
#include <QVariantList>

#include "application/ports/transfer_log_repository.hpp"
#include "application/transfer_types.hpp"
#include "domain/peer.hpp"

namespace Infrastructure {
class TcpTransferConnection;
class TcpTransferServer;
}

namespace Application {

class TransferService final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList activeTransfers READ activeTransfers NOTIFY activeTransfersChanged)
    Q_PROPERTY(QVariantList historyEntries READ historyEntries NOTIFY historyEntriesChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged)
    Q_PROPERTY(bool listening READ listening NOTIFY listeningChanged)
    Q_PROPERTY(int listeningPort READ listeningPort NOTIFY listeningChanged)
    Q_PROPERTY(QString downloadDirectory READ downloadDirectory CONSTANT)

public:
    TransferService(const QString &downloadDirectory,
                    const QString &localPeerName,
                    TransferLogRepository *repository,
                    QObject *parent = nullptr);

    QVariantList activeTransfers() const;
    QVariantList historyEntries() const;
    QString statusMessage() const;
    QString errorMessage() const;
    bool listening() const;
    int listeningPort() const;
    QString downloadDirectory() const;

    bool startListening(quint16 port);
    void sendFile(const QString &host, quint16 port, const QString &filePath);
    void reloadHistory();
    void clearErrorMessage();

signals:
    void activeTransfersChanged();
    void historyEntriesChanged();
    void statusMessageChanged();
    void errorMessageChanged();
    void listeningChanged();

private slots:
    void onIncomingConnection(Infrastructure::TcpTransferConnection *connection);
    void onConnectionMetadataReady();
    void onConnectionProgressChanged();
    void onConnectionFinished();
    void onConnectionFailed();

private:
    void attachConnection(Infrastructure::TcpTransferConnection *connection, bool addImmediately);
    void upsertActiveTransfer(Infrastructure::TcpTransferConnection *connection);
    void removeActiveTransfer(const QString &transferId);
    void appendHistoryEntry(Infrastructure::TcpTransferConnection *connection);
    QVariantMap toMap(const ActiveTransfer &transfer) const;
    QVariantMap toMap(const TransferHistoryEntry &entry) const;
    QString formatTimestamp(const QDateTime &timestamp) const;
    void setStatusMessage(const QString &message);
    void setErrorMessage(const QString &message);

    Domain::Peer m_localPeer;
    QString m_downloadDirectory;
    TransferLogRepository *m_repository = nullptr;
    Infrastructure::TcpTransferServer *m_server = nullptr;
    QHash<QString, ActiveTransfer> m_activeTransfers;
    QList<TransferHistoryEntry> m_historyEntries;
    QString m_statusMessage;
    QString m_errorMessage;
};

} // namespace Application

#endif // APPLICATION_TRANSFER_SERVICE_HPP
