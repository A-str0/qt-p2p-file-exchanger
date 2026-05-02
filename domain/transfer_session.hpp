#ifndef DOMAIN_TRANSFER_SESSION_HPP
#define DOMAIN_TRANSFER_SESSION_HPP

#include <QUuid>
#include <QtGlobal>

#include "domain/chunk.hpp"
#include "domain/file.hpp"
#include "domain/peer.hpp"

namespace Domain {

using TransferSessionId = QUuid;

enum class TransferDirection {
    Incoming,
    Outgoing
};

enum class TransferStatus {
    Pending,
    InProgress,
    Completed,
    Failed,
    Cancelled
};

class TransferSession final
{
public:
    static constexpr quint64 DefaultChunkSizeBytes = 64ULL * 1024ULL;

    TransferSession();
    TransferSession(
        const TransferSessionId &id,
        const PeerId &localPeerId,
        const PeerId &remotePeerId,
        const FileId &fileId,
        TransferDirection direction,
        quint64 chunkSizeBytes = DefaultChunkSizeBytes);

    static TransferSession createIncoming(const PeerId &localPeerId,
                                          const PeerId &remotePeerId,
                                          const FileId &fileId,
                                          quint64 chunkSizeBytes = DefaultChunkSizeBytes);

    static TransferSession createOutgoing(const PeerId &localPeerId,
                                          const PeerId &remotePeerId,
                                          const FileId &fileId,
                                          quint64 chunkSizeBytes = DefaultChunkSizeBytes);

    bool isValid() const;
    bool isFinished() const;
    bool hasMoreChunks(quint64 fileSizeBytes) const;
    quint64 remainingBytes(quint64 fileSizeBytes) const;
    quint64 totalChunkCount(quint64 fileSizeBytes) const;
    int progressPercent(quint64 fileSizeBytes) const;

    Chunk nextChunk(quint64 fileSizeBytes) const;

    void start();
    void advance(const Chunk &chunk, quint64 fileSizeBytes);
    void complete(quint64 fileSizeBytes);
    void cancel();
    void fail();

    TransferSessionId m_id;
    PeerId m_localPeerId;
    PeerId m_remotePeerId;
    FileId m_fileId;
    TransferDirection m_direction = TransferDirection::Outgoing;
    TransferStatus m_status = TransferStatus::Pending;
    quint64 m_chunkSizeBytes = DefaultChunkSizeBytes;
    quint64 m_transferredBytes = 0;

private:
    Chunk chunkAt(quint64 index, quint64 fileSizeBytes) const;
};

} // namespace Domain

#endif // DOMAIN_TRANSFER_SESSION_HPP
