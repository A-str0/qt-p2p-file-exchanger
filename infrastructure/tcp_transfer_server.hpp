#ifndef INFRASTRUCTURE_TCP_TRANSFER_SERVER_HPP
#define INFRASTRUCTURE_TCP_TRANSFER_SERVER_HPP

#include <QObject>
#include <QString>
#include <QTcpServer>

#include "domain/peer.hpp"

namespace Infrastructure {

class TcpTransferConnection;

class TcpTransferServer final : public QObject
{
    Q_OBJECT

public:
    TcpTransferServer(const Domain::Peer &localPeer,
                      const QString &downloadDirectory,
                      QObject *parent = nullptr);

    bool startListening(quint16 port, QString *errorMessage);
    bool isListening() const;
    quint16 serverPort() const;

signals:
    void incomingConnection(Infrastructure::TcpTransferConnection *connection);

private slots:
    void handleNewConnection();

private:
    Domain::Peer m_localPeer;
    QString m_downloadDirectory;
    QTcpServer m_server;
};

} // namespace Infrastructure

#endif // INFRASTRUCTURE_TCP_TRANSFER_SERVER_HPP
