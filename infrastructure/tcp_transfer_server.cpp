#include "infrastructure/tcp_transfer_server.hpp"

#include "infrastructure/tcp_transfer_connection.hpp"

namespace Infrastructure {

TcpTransferServer::TcpTransferServer(const Domain::Peer &localPeer,
                                     const QString &downloadDirectory,
                                     QObject *parent)
    : QObject(parent)
    , m_localPeer(localPeer)
    , m_downloadDirectory(downloadDirectory)
{
    connect(&m_server, &QTcpServer::newConnection, this, &TcpTransferServer::handleNewConnection);
}

bool TcpTransferServer::startListening(quint16 port, QString *errorMessage)
{
    if (m_server.isListening() && m_server.serverPort() == port) {
        return true;
    }

    if (m_server.isListening()) {
        m_server.close();
    }

    if (!m_server.listen(QHostAddress::Any, port)) {
        if (errorMessage != nullptr) {
            *errorMessage = m_server.errorString();
        }
        return false;
    }

    return true;
}

bool TcpTransferServer::isListening() const
{
    return m_server.isListening();
}

quint16 TcpTransferServer::serverPort() const
{
    return m_server.serverPort();
}

void TcpTransferServer::handleNewConnection()
{
    while (m_server.hasPendingConnections()) {
        QTcpSocket *socket = m_server.nextPendingConnection();
        auto *connection
            = new TcpTransferConnection(m_localPeer, socket, m_downloadDirectory, this);
        emit incomingConnection(connection);
    }
}

} // namespace Infrastructure
