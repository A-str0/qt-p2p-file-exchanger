#ifndef PRESENTATION_MAIN_WINDOW_HPP
#define PRESENTATION_MAIN_WINDOW_HPP

#include <QMainWindow>
#include <QString>
#include <QVariantMap>

class QTableWidgetItem;

namespace Ui {
class MainWindow;
}

namespace Presentation {

class AppViewModel;

class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(AppViewModel *viewModel, QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    void configureTables();
    void connectUi();

    void updateStatusMessage();
    void updateErrorMessage();
    void updateSelectedFilePath();
    void updateActiveTransfers();
    void updateHistoryEntries();
    void updateRemotePeerLabel();

    void browseFile();
    void sendFile();
    void openSettings();
    void loadSettings();
    void saveSettings() const;

    static QString peerText(const QVariantMap &entry);
    static QString bytesText(const QVariantMap &entry);
    static QTableWidgetItem *createItem(const QString &text);

    Ui::MainWindow *ui = nullptr;
    AppViewModel *m_viewModel = nullptr;
    QString m_remoteHost;
    QString m_remotePort;
};

} // namespace Presentation

#endif // PRESENTATION_MAIN_WINDOW_HPP
