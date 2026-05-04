#include "presentation/app_view_model.hpp"

#include <QFileDialog>

#include "application/transfer_service.hpp"

namespace Presentation {

AppViewModel::AppViewModel(Application::TransferService *service, QObject *parent)
    : QObject(parent)
    , m_service(service)
{
    connect(m_service, &Application::TransferService::activeTransfersChanged, this, &AppViewModel::activeTransfersChanged);
    connect(m_service, &Application::TransferService::historyEntriesChanged, this, &AppViewModel::historyEntriesChanged);
    connect(m_service, &Application::TransferService::statusMessageChanged, this, &AppViewModel::statusMessageChanged);
    connect(m_service, &Application::TransferService::errorMessageChanged, this, &AppViewModel::errorMessageChanged);
    connect(m_service, &Application::TransferService::listeningChanged, this, &AppViewModel::listeningChanged);
}

QVariantList AppViewModel::activeTransfers() const
{
    return m_service->activeTransfers();
}

QVariantList AppViewModel::historyEntries() const
{
    return m_service->historyEntries();
}

QString AppViewModel::statusMessage() const
{
    return m_service->statusMessage();
}

QString AppViewModel::errorMessage() const
{
    return m_service->errorMessage();
}

bool AppViewModel::listening() const
{
    return m_service->listening();
}

int AppViewModel::listeningPort() const
{
    return m_service->listeningPort();
}

QString AppViewModel::downloadDirectory() const
{
    return m_service->downloadDirectory();
}

QString AppViewModel::selectedFilePath() const
{
    return m_selectedFilePath;
}

void AppViewModel::setSelectedFilePath(const QString &path)
{
    const QString trimmedPath = path.trimmed();
    if (m_selectedFilePath == trimmedPath) {
        return;
    }

    m_selectedFilePath = trimmedPath;
    emit selectedFilePathChanged();
}

void AppViewModel::startListening(const QString &portText)
{
    m_service->startListening(parsePort(portText));
}

void AppViewModel::sendFile(const QString &host, const QString &portText, const QString &filePath)
{
    setSelectedFilePath(filePath);
    m_service->sendFile(host.trimmed(), parsePort(portText), m_selectedFilePath);
}

void AppViewModel::chooseFile()
{
    const QString filePath = QFileDialog::getOpenFileName(
        nullptr,
        "Select file to send",
        m_selectedFilePath);

    if (!filePath.isEmpty()) {
        setSelectedFilePath(filePath);
    }
}

void AppViewModel::reloadHistory()
{
    m_service->reloadHistory();
}

void AppViewModel::clearError()
{
    m_service->clearErrorMessage();
}

quint16 AppViewModel::parsePort(const QString &portText) const
{
    bool ok = false;
    const int value = portText.trimmed().toInt(&ok);
    if (!ok || value <= 0 || value > 65535) {
        return 0;
    }

    return static_cast<quint16>(value);
}

} // namespace Presentation
