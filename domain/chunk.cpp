#include "domain/chunk.hpp"

#include <stdexcept>

namespace Domain {

Chunk::Chunk() = default;

Chunk::Chunk(quint64 index, quint64 offset, quint64 sizeBytes)
    : m_index(index)
    , m_offset(offset)
    , m_sizeBytes(sizeBytes)
{
    if (m_sizeBytes == 0) {
        throw std::invalid_argument("Chunk size must be greater than zero.");
    }
}

quint64 Chunk::endOffset() const
{
    return m_offset + m_sizeBytes;
}

bool Chunk::isValid() const
{
    return m_sizeBytes > 0;
}

} // namespace Domain
