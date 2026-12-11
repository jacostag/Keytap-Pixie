cmake_minimum_required(VERSION 3.22)
project(keytap VERSION 1.3.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
option(KEYTAP_BUILD_TESTS "Build Qt6::Test unit tests" ON)

find_package(ECM 6.0.0 REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)
include(FeatureSummary)

find_package(Qt6 6.7 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Quick
    QuickControls2
    DBus
)

qt_policy(SET QTP0001 NEW)
qt_policy(SET QTP0004 NEW)

find_package(KF6 6.6 REQUIRED COMPONENTS
    CoreAddons
    I18n
    Config
    Kirigami
    StatusNotifierItem
    GlobalAccel
)

find_package(Plasma REQUIRED)
find_package(LayerShellQt REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBEVDEV REQUIRED IMPORTED_TARGET libevdev)

# 1. Privacy-first background key pulse daemon (~4 MB RSS, zero keycode storage)
add_executable(keytap-daemon
    daemon/KeyCounterDaemon.hpp
    daemon/KeyCounterDaemon.cpp
)
target_link_libraries(keytap-daemon PRIVATE
    Qt6::Core
    Qt6::DBus
    PkgConfig::LIBEVDEV
)
install(TARGETS keytap-daemon ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})

# 2. Unprivileged Qt6 + Kirigami UI & Wayland Floating Overlay
add_executable(keytap-ui
    src/main.cpp
    src/ClockMath.hpp
    src/CustomizationCatalog.hpp
    src/SceneLayout.hpp
    src/GamificationEngine.hpp
    src/GamificationEngine.cpp
    src/SpriteSheetProvider.hpp
    src/SpriteSheetProvider.cpp
    src/DaemonClient.hpp
    src/DaemonClient.cpp
    src/GlobalShortcuts.hpp
    src/GlobalShortcuts.cpp
    assets/icons.qrc
)

qt_add_qml_module(keytap-ui
    URI org.kde.keytap
    VERSION 1.0
    QML_FILES
        qml/FloatingOverlay.qml
        qml/MainCompanion.qml
)

target_include_directories(keytap-ui PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(keytap-ui PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::DBus
    KF6::CoreAddons
    KF6::I18n
    KF6::I18nQml
    KF6::ConfigCore
    KF6::Kirigami
    KF6::StatusNotifierItem
    KF6::GlobalAccel
    LayerShellQt::Interface
)
install(TARGETS keytap-ui ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
install(PROGRAMS org.kde.keytap.desktop DESTINATION ${KDE_INSTALL_APPDIR})
install(FILES assets/icons/org.kde.keytap.svg DESTINATION ${KDE_INSTALL_ICONDIR}/hicolor/scalable/apps)
install(FILES assets/icons/org.kde.keytap.png DESTINATION ${KDE_INSTALL_ICONDIR}/hicolor/256x256/apps)
install(FILES assets/icons/tray-enabled-dark.svg RENAME keytap-tray-enabled-dark.svg DESTINATION ${KDE_INSTALL_ICONDIR}/hicolor/scalable/status)
install(FILES assets/icons/tray-disabled-dark.svg RENAME keytap-tray-disabled-dark.svg DESTINATION ${KDE_INSTALL_ICONDIR}/hicolor/scalable/status)
install(FILES assets/icons/tray-enabled-light.svg RENAME keytap-tray-enabled-light.svg DESTINATION ${KDE_INSTALL_ICONDIR}/hicolor/scalable/status)
install(FILES assets/icons/tray-disabled-light.svg RENAME keytap-tray-disabled-light.svg DESTINATION ${KDE_INSTALL_ICONDIR}/hicolor/scalable/status)

configure_file(
    daemon/keytap-daemon.service.in
    ${CMAKE_CURRENT_BINARY_DIR}/keytap-daemon.service
    @ONLY
)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/keytap-daemon.service
    DESTINATION ${KDE_INSTALL_SYSTEMDUSERUNITDIR}
)

# 3. Optional Plasma 6 Plasmoid Applet wrapper
plasma_install_package(plasmoid org.kde.keytap.applet)

# 4. Lightweight Qt6::Test unit tests
if(KEYTAP_BUILD_TESTS)
    find_package(Qt6 6.7 QUIET COMPONENTS Test)
    if(Qt6Test_FOUND)
        enable_testing()
        add_executable(keytap-tests
            tests/TestGamificationEngine.cpp
            src/ClockMath.hpp
            src/CustomizationCatalog.hpp
            src/SceneLayout.hpp
            src/GamificationEngine.hpp
            src/GamificationEngine.cpp
            src/SpriteSheetProvider.hpp
            src/SpriteSheetProvider.cpp
        )
        target_include_directories(keytap-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
        target_link_libraries(keytap-tests PRIVATE
            Qt6::Core
            Qt6::Gui
            Qt6::Quick
            Qt6::DBus
            Qt6::Test
            KF6::ConfigCore
        )
        add_test(NAME keytap-tests COMMAND keytap-tests)
        set_tests_properties(keytap-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    endif()
endif()

feature_summary(WHAT ALL FATAL_ON_MISSING_REQUIRED_PACKAGES)
