#include "domain/transfer_session.hpp"

#include <algorithm>
#include <stdexcept>

namespace Domain {

TransferSession::TransferSession() = default;

TransferSession TransferSession::createIncoming(
    const PeerId &localPeerId,
    const PeerId &remotePeerId,
    const FileId &fileId,
    quint64 chunkSizeBytes)
{
    return TransferSession(
        QUuid::createUuid(),
        localPeerId,
        remotePeerId,
        fileId,
        TransferDirection::Incoming,
        chunkSizeBytes);
}

TransferSession TransferSession::createOutgoing(
    const PeerId &localPeerId,
    const PeerId &remotePeerId,
    const FileId &fileId,
    quint64 chunkSizeBytes)
{
    return TransferSession(
        QUuid::createUuid(),
        localPeerId,
        remotePeerId,
        fileId,
        TransferDirection::Outgoing,
        chunkSizeBytes);
}

TransferSession::TransferSession(
    const TransferSessionId &id,
    const PeerId &localPeerId,
    const PeerId &remotePeerId,
    const FileId &fileId,
    TransferDirection direction,
    quint64 chunkSizeBytes)
    : m_id(id)
    , m_localPeerId(localPeerId)
    , m_remotePeerId(remotePeerId)
    , m_fileId(fileId)
    , m_direction(direction)
    , m_chunkSizeBytes(chunkSizeBytes == 0 ? DefaultChunkSizeBytes : chunkSizeBytes)
{
    if (m_chunkSizeBytes == 0) {
        throw std::invalid_argument("Chunk size must be greater than zero.");
    }
}

bool TransferSession::isValid() const
{
    return !m_id.isNull() && !m_localPeerId.isNull() && !m_remotePeerId.isNull()
           && m_localPeerId != m_remotePeerId && !m_fileId.isNull();
}

bool TransferSession::isFinished() const
{
    return m_status == TransferStatus::Completed || m_status == TransferStatus::Failed
           || m_status == TransferStatus::Cancelled;
}

bool TransferSession::hasMoreChunks(quint64 fileSizeBytes) const
{
    return !isFinished() && m_transferredBytes < fileSizeBytes;
}

quint64 TransferSession::remainingBytes(quint64 fileSizeBytes) const
{
    if (m_transferredBytes >= fileSizeBytes) {
        return 0;
    }

    return fileSizeBytes - m_transferredBytes;
}

quint64 TransferSession::totalChunkCount(quint64 fileSizeBytes) const
{
    if (fileSizeBytes == 0) {
        return 0;
    }

    return (fileSizeBytes + m_chunkSizeBytes - 1) / m_chunkSizeBytes;
}

int TransferSession::progressPercent(quint64 fileSizeBytes) const
{
    if (fileSizeBytes == 0) {
        return m_status == TransferStatus::Completed ? 100 : 0;
    }

    const quint64 percent = std::min<quint64>((m_transferredBytes * 100) / fileSizeBytes, 100);
    return static_cast<int>(percent);
}

Chunk TransferSession::chunkAt(quint64 index, quint64 fileSizeBytes) const
{
    if (index >= totalChunkCount(fileSizeBytes)) {
        throw std::out_of_range("Chunk index is out of range for this transfer.");
    }

    const quint64 offset = index * m_chunkSizeBytes;
    const quint64 sizeBytes = std::min(m_chunkSizeBytes, fileSizeBytes - offset);
    return Chunk(index, offset, sizeBytes);
}

Chunk TransferSession::nextChunk(quint64 fileSizeBytes) const
{
    if (!hasMoreChunks(fileSizeBytes)) {
        throw std::logic_error("Transfer session has no more chunks.");
    }

    return chunkAt(m_transferredBytes / m_chunkSizeBytes, fileSizeBytes);
}

void TransferSession::start()
{
    if (m_status != TransferStatus::Pending) {
        throw std::logic_error("Transfer session cannot be started from its current state.");
    }

    m_status = TransferStatus::InProgress;
}

void TransferSession::advance(const Chunk &chunk, quint64 fileSizeBytes)
{
    if (m_status == TransferStatus::Pending) {
        start();
    }

    if (m_status != TransferStatus::InProgress) {
        throw std::logic_error("Chunk can only be marked for an active transfer session.");
    }

    const Chunk expectedChunk = nextChunk(fileSizeBytes);
    if (chunk.m_index != expectedChunk.m_index || chunk.m_offset != expectedChunk.m_offset
        || chunk.m_sizeBytes != expectedChunk.m_sizeBytes) {
        throw std::logic_error("Chunk does not match the current transfer position.");
    }

    m_transferredBytes += chunk.m_sizeBytes;

    if (m_transferredBytes > fileSizeBytes) {
        throw std::logic_error("Transferred bytes exceed file size.");
    }

    if (m_transferredBytes == fileSizeBytes) {
        complete(fileSizeBytes);
    }
}

void TransferSession::complete(quint64 fileSizeBytes)
{
    if (m_status != TransferStatus::InProgress && !(m_status == TransferStatus::Pending && fileSizeBytes == 0)) {
        throw std::logic_error("Only an active transfer session can be completed.");
    }

    if (fileSizeBytes != 0 && m_transferredBytes != fileSizeBytes) {
        throw std::logic_error("Transfer session cannot be completed before all file bytes are transferred.");
    }

    if (fileSizeBytes == 0) {
        m_transferredBytes = 0;
    }

    m_status = TransferStatus::Completed;
}

void TransferSession::cancel()
{
    if (isFinished()) {
        throw std::logic_error("Transfer session cannot be cancelled from its current state.");
    }

    m_status = TransferStatus::Cancelled;
}

void TransferSession::fail()
{
    if (isFinished()) {
        throw std::logic_error("Transfer session cannot be failed from its current state.");
    }

    m_status = TransferStatus::Failed;
}

} // namespace Domain
