#ifndef PRESENTATION_APP_VIEW_MODEL_HPP
#define PRESENTATION_APP_VIEW_MODEL_HPP

#include <QObject>
#include <QVariantList>

namespace Application {
class TransferService;
}

namespace Presentation {

class AppViewModel final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList activeTransfers READ activeTransfers NOTIFY activeTransfersChanged)
    Q_PROPERTY(QVariantList historyEntries READ historyEntries NOTIFY historyEntriesChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged)
    Q_PROPERTY(bool listening READ listening NOTIFY listeningChanged)
    Q_PROPERTY(int listeningPort READ listeningPort NOTIFY listeningChanged)
    Q_PROPERTY(QString downloadDirectory READ downloadDirectory CONSTANT)
    Q_PROPERTY(QString selectedFilePath READ selectedFilePath WRITE setSelectedFilePath NOTIFY selectedFilePathChanged)

public:
    explicit AppViewModel(Application::TransferService *service, QObject *parent = nullptr);

    QVariantList activeTransfers() const;
    QVariantList historyEntries() const;
    QString statusMessage() const;
    QString errorMessage() const;
    bool listening() const;
    int listeningPort() const;
    QString downloadDirectory() const;
    QString selectedFilePath() const;

    void setSelectedFilePath(const QString &path);

    Q_INVOKABLE void startListening(const QString &portText);
    Q_INVOKABLE void sendFile(const QString &host, const QString &portText, const QString &filePath);
    Q_INVOKABLE void chooseFile();
    Q_INVOKABLE void reloadHistory();
    Q_INVOKABLE void clearError();

signals:
    void activeTransfersChanged();
    void historyEntriesChanged();
    void statusMessageChanged();
    void errorMessageChanged();
    void listeningChanged();
    void selectedFilePathChanged();

private:
    quint16 parsePort(const QString &portText) const;

    Application::TransferService *m_service = nullptr;
    QString m_selectedFilePath;
};

} // namespace Presentation

#endif // PRESENTATION_APP_VIEW_MODEL_HPP
