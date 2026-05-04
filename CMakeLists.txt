cmake_minimum_required(VERSION 3.16)

project(course_part3 VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Network Sql Widgets)

qt_standard_project_setup(REQUIRES 6.10)

qt_add_executable(appcourse_part3
    main.cpp
)

target_sources(appcourse_part3 PRIVATE
    application/ports/transfer_log_repository.hpp
    application/transfer_service.cpp
    application/transfer_service.hpp
    application/transfer_types.hpp
    domain/chunk.cpp
    domain/chunk.hpp
    domain/file.cpp
    domain/file.hpp
    domain/peer.cpp
    domain/peer.hpp
    domain/transfer_session.cpp
    domain/transfer_session.hpp
    infrastructure/app_config.cpp
    infrastructure/app_config.hpp
    infrastructure/sql_transfer_log_repository.cpp
    infrastructure/sql_transfer_log_repository.hpp
    infrastructure/tcp_transfer_connection.cpp
    infrastructure/tcp_transfer_connection.hpp
    infrastructure/tcp_transfer_server.cpp
    infrastructure/tcp_transfer_server.hpp
    presentation/app_view_model.cpp
    presentation/app_view_model.hpp
    presentation/main_window.cpp
    presentation/main_window.hpp
    presentation/main_window.ui
    presentation/settings_dialog.cpp
    presentation/settings_dialog.hpp
    presentation/settings_dialog.ui
)

target_include_directories(appcourse_part3 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(appcourse_part3 PROPERTIES
#    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.appcourse_part3
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(appcourse_part3
    PRIVATE Qt6::Network Qt6::Sql Qt6::Widgets
)

install(TARGETS appcourse_part3
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
