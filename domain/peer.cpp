#include "domain/peer.hpp"

#include <stdexcept>
#include <utility>

namespace Domain {

namespace {

QString normalizedDisplayName(QString displayName)
{
    return displayName.trimmed();
}

void validatePeerId(const PeerId &id)
{
    if (id.isNull()) {
        throw std::invalid_argument("Peer id must not be null.");
    }
}

} // namespace

Peer::Peer() = default;

Peer::Peer(const PeerId &id, QString displayName)
    : m_id(id)
    , m_displayName(normalizedDisplayName(std::move(displayName)))
{
    validatePeerId(m_id);
}

Peer Peer::create(QString displayName)
{
    return Peer(QUuid::createUuid(), std::move(displayName));
}

bool Peer::isValid() const
{
    return !m_id.isNull();
}

} // namespace Domain
