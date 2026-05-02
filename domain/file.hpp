#ifndef DOMAIN_FILE_HPP
#define DOMAIN_FILE_HPP

#include <QString>
#include <QUuid>
#include <QtGlobal>

namespace Domain {

using FileId = QUuid;

class File final
{
public:
    File();
    File(const FileId &id, QString name, quint64 sizeBytes);

    static File create(QString name, quint64 sizeBytes);

    bool isValid() const;

    FileId m_id;
    QString m_name;
    quint64 m_sizeBytes = 0;

private:
};

} // namespace Domain

#endif // DOMAIN_FILE_HPP
