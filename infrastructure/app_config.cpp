#include "infrastructure/app_config.hpp"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QHostInfo>
#include <QSettings>
#include <QStandardPaths>

namespace Infrastructure {

AppConfig parseAppConfig(QCoreApplication &application)
{
    AppConfig config;

    const QString defaultDownloadRoot
        = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    const QString fallbackDownloadRoot = QDir::currentPath();
    const QString effectiveDownloadRoot
        = defaultDownloadRoot.isEmpty() ? fallbackDownloadRoot : defaultDownloadRoot;

    config.downloadDirectory
        = QDir(effectiveDownloadRoot).filePath("course_part3_downloads");
    config.peerName = QHostInfo::localHostName();
    if (config.peerName.trimmed().isEmpty()) {
        config.peerName = "Local peer";
    }

    QSettings settings;
    bool configuredListenPortOk = false;
    const int configuredListenPort
        = settings.value("network/listenPort", config.listenPort).toInt(&configuredListenPortOk);
    if (configuredListenPortOk && configuredListenPort > 0 && configuredListenPort <= 65535) {
        config.listenPort = static_cast<quint16>(configuredListenPort);
    }

    QCommandLineParser parser;
    parser.setApplicationDescription("TCP file transfer application with DB logging.");
    parser.addHelpOption();

    QCommandLineOption dbDriverOption("db-driver", "Database driver.", "driver", config.database.driver);
    QCommandLineOption dbNameOption("db-name", "Database name or SQLite path.", "name", config.database.databaseName);
    QCommandLineOption dbHostOption("db-host", "Database host.", "host");
    QCommandLineOption dbPortOption("db-port", "Database port.", "port");
    QCommandLineOption dbUserOption("db-user", "Database user.", "user");
    QCommandLineOption dbPasswordOption("db-password", "Database password.", "password");
    QCommandLineOption downloadDirOption("download-dir", "Directory for received files.", "path", config.downloadDirectory);
    QCommandLineOption peerNameOption("peer-name", "Displayed name of the current peer.", "name", config.peerName);
    QCommandLineOption listenPortOption(
        "listen-port",
        "Port to listen on at startup.",
        "port",
        QString::number(config.listenPort));

    parser.addOption(dbDriverOption);
    parser.addOption(dbNameOption);
    parser.addOption(dbHostOption);
    parser.addOption(dbPortOption);
    parser.addOption(dbUserOption);
    parser.addOption(dbPasswordOption);
    parser.addOption(downloadDirOption);
    parser.addOption(peerNameOption);
    parser.addOption(listenPortOption);

    parser.process(application);

    config.database.driver = parser.value(dbDriverOption).trimmed();
    config.database.databaseName = parser.value(dbNameOption).trimmed();
    config.database.host = parser.value(dbHostOption).trimmed();
    config.database.userName = parser.value(dbUserOption).trimmed();
    config.database.password = parser.value(dbPasswordOption);
    config.downloadDirectory = parser.value(downloadDirOption).trimmed();
    config.peerName = parser.value(peerNameOption).trimmed();

    bool portOk = false;
    const int databasePort = parser.value(dbPortOption).toInt(&portOk);
    config.database.port = portOk ? databasePort : -1;

    bool listenPortOk = false;
    const int listenPort = parser.value(listenPortOption).toInt(&listenPortOk);
    if (listenPortOk && listenPort > 0 && listenPort <= 65535) {
        config.listenPort = static_cast<quint16>(listenPort);
    }

    if (config.downloadDirectory.isEmpty()) {
        config.downloadDirectory = QDir::currentPath();
    }

    if (config.peerName.isEmpty()) {
        config.peerName = "Local peer";
    }

    return config;
}

} // namespace Infrastructure
