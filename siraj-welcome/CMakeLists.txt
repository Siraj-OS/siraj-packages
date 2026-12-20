cmake_minimum_required(VERSION 3.24)
project(siraj-welcome VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

include(GNUInstallDirs)
include(CTest)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Widgets Qml Quick QuickControls2 Network DBus Test)
find_package(KF6Config 6.0 REQUIRED)
find_package(KF6CoreAddons 6.0 REQUIRED)

set(SIRAJ_KIRIGAMI_QML_DIR "" CACHE PATH "Directory containing org.kde.kirigami/qmldir")
if(NOT SIRAJ_KIRIGAMI_QML_DIR)
    get_filename_component(_qt_prefix "${Qt6Core_DIR}/../../.." ABSOLUTE)
    find_path(_siraj_kirigami_qml_dir
        NAMES qmldir
        HINTS ${CMAKE_PREFIX_PATH} "${_qt_prefix}"
        PATH_SUFFIXES
            "${CMAKE_INSTALL_LIBDIR}/qt6/qml/org/kde/kirigami"
            lib/qt6/qml/org/kde/kirigami
            lib64/qt6/qml/org/kde/kirigami
            share/qt6/qml/org/kde/kirigami
    )
    if(_siraj_kirigami_qml_dir)
        set(SIRAJ_KIRIGAMI_QML_DIR "${_siraj_kirigami_qml_dir}" CACHE PATH "Directory containing org.kde.kirigami/qmldir" FORCE)
    endif()
endif()
if(NOT SIRAJ_KIRIGAMI_QML_DIR)
    message(WARNING "org.kde.kirigami QML module not found at configure time; runtime requires kf6-kirigami.")
endif()

add_library(siraj_welcome_core STATIC
    src/PrayerCalculator.cpp
    src/PrayerCalculator.h
    src/SystemConfigHelper.cpp
    src/SystemConfigHelper.h
    src/WelcomeBackend.cpp
    src/WelcomeBackend.h
)

target_include_directories(siraj_welcome_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(siraj_welcome_core PRIVATE
    QT_NO_KEYWORDS
    SIRAJ_KF6CONFIG_MAJOR=${KF6Config_VERSION_MAJOR}
    SIRAJ_KF6CONFIG_MINOR=${KF6Config_VERSION_MINOR}
)

target_link_libraries(siraj_welcome_core PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Network
    Qt6::DBus
    KF6::ConfigCore
    KF6::CoreAddons
)

add_executable(siraj-welcome
    src/main.cpp
    resources.qrc
)

get_filename_component(_dev_branding_dir "${CMAKE_CURRENT_SOURCE_DIR}/../../distro-branding" ABSOLUTE)
target_compile_definitions(siraj-welcome PRIVATE
    QT_NO_KEYWORDS
    SIRAJ_DEV_BRANDING_DIR="${_dev_branding_dir}"
)

target_link_libraries(siraj-welcome PRIVATE
    siraj_welcome_core
)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

install(TARGETS siraj-welcome DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES data/org.sirajos.welcome.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES data/org.sirajos.welcome.autostart.desktop
        DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/xdg/autostart
        RENAME org.sirajos.welcome.desktop)
install(FILES data/org.sirajos.welcome.metainfo.xml DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
