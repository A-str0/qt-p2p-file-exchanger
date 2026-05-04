#include "presentation/settings_dialog.hpp"

#include "ui_settings_dialog.h"

#include <QDir>
#include <QIntValidator>

#include "presentation/app_view_model.hpp"

namespace Presentation {

SettingsDialog::SettingsDialog(AppViewModel *viewModel,
                               const QString &remoteHost,
                               const QString &remotePort,
                               QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::SettingsDialog)
    , m_viewModel(viewModel)
{
    ui->setupUi(this);

    auto *portValidator = new QIntValidator(1, 65535, this);
    ui->listenPortLineEdit->setValidator(portValidator);
    ui->remotePortLineEdit->setValidator(new QIntValidator(1, 65535, this));

    ui->listenPortLineEdit->setText(m_viewModel->listening()
                                        ? QString::number(m_viewModel->listeningPort())
                                        : QStringLiteral("9000"));
    ui->remoteHostLineEdit->setText(remoteHost);
    ui->remotePortLineEdit->setText(remotePort);
    ui->downloadDirectoryValueLabel->setText(
        QDir::toNativeSeparators(m_viewModel->downloadDirectory()));

    connect(m_viewModel, &AppViewModel::listeningChanged, this, &SettingsDialog::updateServerInfo);
    connect(m_viewModel, &AppViewModel::statusMessageChanged, this, &SettingsDialog::updateServerInfo);

    updateServerInfo();
}

SettingsDialog::~SettingsDialog()
{
    delete ui;
}

QString SettingsDialog::listenPort() const
{
    return ui->listenPortLineEdit->text().trimmed();
}

QString SettingsDialog::remoteHost() const
{
    return ui->remoteHostLineEdit->text().trimmed();
}

QString SettingsDialog::remotePort() const
{
    return ui->remotePortLineEdit->text().trimmed();
}

void SettingsDialog::updateServerInfo()
{
    ui->serverStateValueLabel->setText(m_viewModel->listening()
                                           ? tr("Listening on %1").arg(m_viewModel->listeningPort())
                                           : tr("Server is stopped"));
    ui->statusMessageValueLabel->setText(m_viewModel->statusMessage());
}

} // namespace Presentation
