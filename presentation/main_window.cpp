#include "presentation/main_window.hpp"

#include "ui_main_window.h"

#include <QAction>
#include <QDir>
#include <QFileDialog>
#include <QHeaderView>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QSettings>
#include <QStatusBar>
#include <QTableWidget>
#include <QTableWidgetItem>

#include "presentation/app_view_model.hpp"
#include "presentation/settings_dialog.hpp"

namespace Presentation {

MainWindow::MainWindow(AppViewModel *viewModel, QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_viewModel(viewModel)
{
    ui->setupUi(this);

    loadSettings();
    configureTables();
    connectUi();

    updateStatusMessage();
    updateErrorMessage();
    updateRemotePeerLabel();
    updateSelectedFilePath();
    updateActiveTransfers();
    updateHistoryEntries();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::configureTables()
{
    ui->activeTransfersTable->setColumnCount(7);
    ui->activeTransfersTable->setHorizontalHeaderLabels({
        tr("File"),
        tr("Direction"),
        tr("Status"),
        tr("Peer"),
        tr("Progress"),
        tr("Bytes"),
        tr("Error"),
    });
    ui->activeTransfersTable->verticalHeader()->setVisible(false);
    ui->activeTransfersTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->activeTransfersTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->activeTransfersTable->setAlternatingRowColors(true);
    ui->activeTransfersTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    ui->activeTransfersTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    ui->activeTransfersTable->horizontalHeader()->setSectionResizeMode(6, QHeaderView::Stretch);

    ui->historyEntriesTable->setColumnCount(9);
    ui->historyEntriesTable->setHorizontalHeaderLabels({
        tr("File"),
        tr("Direction"),
        tr("Status"),
        tr("Peer"),
        tr("Size"),
        tr("Started"),
        tr("Finished"),
        tr("Saved path"),
        tr("Error"),
    });
    ui->historyEntriesTable->verticalHeader()->setVisible(false);
    ui->historyEntriesTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->historyEntriesTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->historyEntriesTable->setAlternatingRowColors(true);
    ui->historyEntriesTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    ui->historyEntriesTable->horizontalHeader()->setSectionResizeMode(7, QHeaderView::Stretch);
    ui->historyEntriesTable->horizontalHeader()->setSectionResizeMode(8, QHeaderView::Stretch);
}

void MainWindow::connectUi()
{
    connect(ui->hideErrorButton, &QPushButton::clicked, m_viewModel, &AppViewModel::clearError);
    connect(ui->browseFileButton, &QPushButton::clicked, this, &MainWindow::browseFile);
    connect(ui->sendButton, &QPushButton::clicked, this, &MainWindow::sendFile);
    connect(ui->reloadHistoryButton, &QPushButton::clicked, m_viewModel, &AppViewModel::reloadHistory);
    connect(ui->actionSettings, &QAction::triggered, this, &MainWindow::openSettings);
    connect(ui->actionExit, &QAction::triggered, this, &QWidget::close);
    connect(ui->filePathLineEdit, &QLineEdit::textChanged, this, [this](const QString &text) {
        m_viewModel->setSelectedFilePath(text);
        ui->sendButton->setEnabled(!text.trimmed().isEmpty());
    });

    connect(m_viewModel, &AppViewModel::statusMessageChanged, this, &MainWindow::updateStatusMessage);
    connect(m_viewModel, &AppViewModel::errorMessageChanged, this, &MainWindow::updateErrorMessage);
    connect(m_viewModel, &AppViewModel::selectedFilePathChanged, this, &MainWindow::updateSelectedFilePath);
    connect(m_viewModel, &AppViewModel::activeTransfersChanged, this, &MainWindow::updateActiveTransfers);
    connect(m_viewModel, &AppViewModel::historyEntriesChanged, this, &MainWindow::updateHistoryEntries);
}

void MainWindow::updateStatusMessage()
{
    statusBar()->showMessage(m_viewModel->statusMessage());
}

void MainWindow::updateErrorMessage()
{
    const QString message = m_viewModel->errorMessage();
    ui->errorFrame->setVisible(!message.isEmpty());
    ui->errorMessageLabel->setText(message);
}

void MainWindow::updateSelectedFilePath()
{
    const QString path = m_viewModel->selectedFilePath();
    if (ui->filePathLineEdit->text() != path) {
        ui->filePathLineEdit->setText(path);
    }

    ui->sendButton->setEnabled(!path.trimmed().isEmpty());
}

void MainWindow::updateRemotePeerLabel()
{
    ui->remotePeerLabel->setText(tr("Получатель: %1:%2").arg(m_remoteHost, m_remotePort));
}

void MainWindow::updateActiveTransfers()
{
    const QVariantList transfers = m_viewModel->activeTransfers();
    ui->noActiveTransfersLabel->setVisible(transfers.isEmpty());
    ui->activeTransfersTable->setVisible(!transfers.isEmpty());
    ui->activeTransfersTable->setRowCount(transfers.size());

    for (int row = 0; row < transfers.size(); ++row) {
        const QVariantMap transfer = transfers.at(row).toMap();
        const QString status = transfer.value(QStringLiteral("status")).toString();

        ui->activeTransfersTable->setItem(row, 0, createItem(transfer.value(QStringLiteral("fileName")).toString()));
        ui->activeTransfersTable->setItem(row, 1, createItem(transfer.value(QStringLiteral("direction")).toString()));

        ui->activeTransfersTable->setItem(row, 2, createItem(status));

        ui->activeTransfersTable->setItem(row, 3, createItem(peerText(transfer)));

        auto *progressBar = new QProgressBar(ui->activeTransfersTable);
        progressBar->setRange(0, 100);
        progressBar->setValue(transfer.value(QStringLiteral("progressPercent")).toInt());
        progressBar->setTextVisible(true);
        ui->activeTransfersTable->setCellWidget(row, 4, progressBar);

        ui->activeTransfersTable->setItem(row, 5, createItem(bytesText(transfer)));
        ui->activeTransfersTable->setItem(row, 6, createItem(transfer.value(QStringLiteral("errorMessage")).toString()));
    }
}

void MainWindow::updateHistoryEntries()
{
    const QVariantList entries = m_viewModel->historyEntries();
    ui->noHistoryEntriesLabel->setVisible(entries.isEmpty());
    ui->historyEntriesTable->setVisible(!entries.isEmpty());
    ui->historyEntriesTable->setRowCount(entries.size());

    for (int row = 0; row < entries.size(); ++row) {
        const QVariantMap entry = entries.at(row).toMap();
        const QString status = entry.value(QStringLiteral("status")).toString();

        ui->historyEntriesTable->setItem(row, 0, createItem(entry.value(QStringLiteral("fileName")).toString()));
        ui->historyEntriesTable->setItem(row, 1, createItem(entry.value(QStringLiteral("direction")).toString()));

        ui->historyEntriesTable->setItem(row, 2, createItem(status));

        ui->historyEntriesTable->setItem(row, 3, createItem(peerText(entry)));
        ui->historyEntriesTable->setItem(
            row,
            4,
            createItem(tr("%1 bytes").arg(entry.value(QStringLiteral("fileSize")).toLongLong())));
        ui->historyEntriesTable->setItem(row, 5, createItem(entry.value(QStringLiteral("startedAt")).toString()));
        ui->historyEntriesTable->setItem(row, 6, createItem(entry.value(QStringLiteral("finishedAt")).toString()));
        ui->historyEntriesTable->setItem(
            row,
            7,
            createItem(QDir::toNativeSeparators(entry.value(QStringLiteral("localPath")).toString())));
        ui->historyEntriesTable->setItem(row, 8, createItem(entry.value(QStringLiteral("errorMessage")).toString()));
    }
}

void MainWindow::browseFile()
{
    const QString filePath = QFileDialog::getOpenFileName(
        this,
        tr("Select file to send"),
        m_viewModel->selectedFilePath());

    if (!filePath.isEmpty()) {
        m_viewModel->setSelectedFilePath(filePath);
    }
}

void MainWindow::sendFile()
{
    m_viewModel->sendFile(
        m_remoteHost,
        m_remotePort,
        ui->filePathLineEdit->text());
}

void MainWindow::openSettings()
{
    SettingsDialog dialog(m_viewModel, m_remoteHost, m_remotePort, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    m_remoteHost = dialog.remoteHost().isEmpty() ? QStringLiteral("127.0.0.1") : dialog.remoteHost();
    m_remotePort = dialog.remotePort().isEmpty() ? QStringLiteral("9001") : dialog.remotePort();

    m_viewModel->startListening(dialog.listenPort());
    saveSettings();
    updateRemotePeerLabel();
}

void MainWindow::loadSettings()
{
    QSettings settings;
    m_remoteHost = settings.value("network/remoteHost", QStringLiteral("127.0.0.1")).toString().trimmed();
    m_remotePort = settings.value("network/remotePort", QStringLiteral("9001")).toString().trimmed();

    if (m_remoteHost.isEmpty()) {
        m_remoteHost = QStringLiteral("127.0.0.1");
    }

    if (m_remotePort.isEmpty()) {
        m_remotePort = QStringLiteral("9001");
    }
}

void MainWindow::saveSettings() const
{
    QSettings settings;
    settings.setValue("network/remoteHost", m_remoteHost);
    settings.setValue("network/remotePort", m_remotePort);
    settings.setValue("network/listenPort", m_viewModel->listeningPort());
}

QString MainWindow::peerText(const QVariantMap &entry)
{
    QString text = QStringLiteral("%1:%2")
                       .arg(entry.value(QStringLiteral("peerHost")).toString())
                       .arg(entry.value(QStringLiteral("peerPort")).toString());
    const QString peerName = entry.value(QStringLiteral("peerName")).toString();
    if (!peerName.isEmpty()) {
        text += QStringLiteral(" (%1)").arg(peerName);
    }

    return text;
}

QString MainWindow::bytesText(const QVariantMap &entry)
{
    return QStringLiteral("%1 / %2 bytes")
        .arg(entry.value(QStringLiteral("transferredBytes")).toLongLong())
        .arg(entry.value(QStringLiteral("totalBytes")).toLongLong());
}

QTableWidgetItem *MainWindow::createItem(const QString &text)
{
    auto *item = new QTableWidgetItem(text);
    item->setFlags(item->flags() & ~Qt::ItemIsEditable);
    return item;
}

} // namespace Presentation
