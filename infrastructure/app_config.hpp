#ifndef INFRASTRUCTURE_APP_CONFIG_HPP
#define INFRASTRUCTURE_APP_CONFIG_HPP

#include <QString>
#include <QtGlobal>

class QCoreApplication;

namespace Infrastructure {

struct DatabaseConfig
{
    QString driver = "QSQLITE";
    QString databaseName = "course_part3.sqlite";
    QString host;
    int port = -1;
    QString userName;
    QString password;
};

struct AppConfig
{
    DatabaseConfig database;
    QString downloadDirectory;
    QString peerName;
    quint16 listenPort = 9000;
};

AppConfig parseAppConfig(QCoreApplication &application);

} // namespace Infrastructure

#endif // INFRASTRUCTURE_APP_CONFIG_HPP
