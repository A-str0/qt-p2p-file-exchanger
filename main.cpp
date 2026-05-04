#include <QApplication>

#include "application/transfer_service.hpp"
#include "infrastructure/app_config.hpp"
#include "infrastructure/sql_transfer_log_repository.hpp"
#include "presentation/app_view_model.hpp"
#include "presentation/main_window.hpp"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("course_part3");
    app.setOrganizationName("course_part3");

    const Infrastructure::AppConfig config = Infrastructure::parseAppConfig(app);
    Infrastructure::SqlTransferLogRepository repository(config.database);
    Application::TransferService transferService(
        config.downloadDirectory,
        config.peerName,
        &repository);
    Presentation::AppViewModel viewModel(&transferService);

    transferService.startListening(config.listenPort);

    Presentation::MainWindow mainWindow(&viewModel);
    mainWindow.show();

    return QCoreApplication::exec();
}
