#ifndef DOMAIN_CHUNK_HPP
#define DOMAIN_CHUNK_HPP

#include <QtGlobal>

namespace Domain {

class Chunk final
{
public:
    Chunk();
    Chunk(quint64 index, quint64 offset, quint64 sizeBytes);

    quint64 endOffset() const;
    bool isValid() const;

    quint64 m_index = 0;
    quint64 m_offset = 0;
    quint64 m_sizeBytes = 0;

private:
};

} // namespace Domain

#endif // DOMAIN_CHUNK_HPP
