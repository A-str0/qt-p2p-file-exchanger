#ifndef PRESENTATION_SETTINGS_DIALOG_HPP
#define PRESENTATION_SETTINGS_DIALOG_HPP

#include <QDialog>

namespace Ui {
class SettingsDialog;
}

namespace Presentation {

class AppViewModel;

class SettingsDialog final : public QDialog
{
    Q_OBJECT

public:
    SettingsDialog(AppViewModel *viewModel,
                   const QString &remoteHost,
                   const QString &remotePort,
                   QWidget *parent = nullptr);
    ~SettingsDialog() override;

    QString listenPort() const;
    QString remoteHost() const;
    QString remotePort() const;

private:
    void updateServerInfo();

    Ui::SettingsDialog *ui = nullptr;
    AppViewModel *m_viewModel = nullptr;
};

} // namespace Presentation

#endif // PRESENTATION_SETTINGS_DIALOG_HPP
