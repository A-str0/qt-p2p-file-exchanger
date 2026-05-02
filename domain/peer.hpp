#ifndef DOMAIN_PEER_HPP
#define DOMAIN_PEER_HPP

#include <QString>
#include <QUuid>

namespace Domain {

using PeerId = QUuid;

class Peer final
{
public:
    Peer();
    Peer(const PeerId &id, QString displayName = {});

    static Peer create(QString displayName = {});

    bool isValid() const;

    PeerId m_id;
    QString m_displayName;

private:
};

} // namespace Domain

#endif // DOMAIN_PEER_HPP
