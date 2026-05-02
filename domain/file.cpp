#include "domain/file.hpp"

#include <stdexcept>
#include <utility>

namespace Domain {

namespace {

QString validatedName(QString name)
{
    name = name.trimmed();
    if (name.isEmpty()) {
        throw std::invalid_argument("File name must not be empty.");
    }

    return name;
}

void validateFileId(const FileId &id)
{
    if (id.isNull()) {
        throw std::invalid_argument("File id must not be null.");
    }
}

} // namespace

File::File() = default;

File::File(const FileId &id, QString name, quint64 sizeBytes)
    : m_id(id)
    , m_name(validatedName(std::move(name)))
    , m_sizeBytes(sizeBytes)
{
    validateFileId(m_id);
}

File File::create(QString name, quint64 sizeBytes)
{
    return File(QUuid::createUuid(), std::move(name), sizeBytes);
}

bool File::isValid() const
{
    return !m_id.isNull() && !m_name.trimmed().isEmpty();
}

} // namespace Domain
