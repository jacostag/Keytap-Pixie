cmake_minimum_required(VERSION 3.22)
project(keytap VERSION 1.7.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
option(BUILD_TESTING "Build unit and headless smoke tests" ON)
option(KEYTAP_BUILD_TESTS "Build Qt6::Test unit and smoke tests" ON)
option(KEYTAP_ENABLE_IPO "Enable link-time optimization (IPO/LTO) for Release builds" ON)

find_package(ECM 6.0.0 REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)
include(FeatureSummary)
include(CheckIPOSupported)

check_ipo_supported(RESULT KEYTAP_IPO_SUPPORTED OUTPUT KEYTAP_IPO_ERROR)

find_package(Qt6 6.7 REQUIRED COMPONENTS
  Core
  Gui
  Widgets
  Quick
  QuickControls2
  DBus
  Network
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

# Internal shared core + QML module library (never installed)
add_library(keytap-core STATIC
  src/ClockMath.hpp
  src/CustomizationCatalog.hpp
  src/SceneLayout.hpp
  src/UpdateChecker.hpp
  src/GamificationEngine.hpp
  src/GamificationEngineInternal.hpp
  src/GamificationEngine.cpp
  src/GamificationEngineModels.cpp
  src/GamificationEnginePersistence.cpp
  src/KeytapDBusBridge.hpp
  src/SpriteSheetProvider.hpp
  src/SpriteSheetProvider.cpp
  src/sprite/SpriteRenderCommon.hpp
  src/sprite/SpriteRoomRenderer.cpp
  src/sprite/SpriteMascotRenderer.cpp
  src/sprite/SpriteWorkerRenderer.cpp
  src/KeyPulseMonitor.hpp
  src/KeyPulseMonitor.cpp
)
qt_add_qml_module(keytap-core
  URI org.kde.keytap
  VERSION 1.0
  OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/org/kde/keytap
  QML_FILES
    qml/FloatingOverlay.qml
    qml/MainCompanion.qml
    qml/tabs/PacksPresetsTab.qml
    qml/tabs/CharactersTab.qml
    qml/tabs/DesktopsMonitorsTab.qml
    qml/tabs/OutfitsColorsTab.qml
    qml/tabs/AccessoriesTab.qml
    qml/tabs/MascotsTab.qml
    qml/tabs/RoomDecorTab.qml
    qml/tabs/HolidaysTab.qml
    qml/tabs/FeatsTab.qml
    qml/tabs/StatsTab.qml
    qml/tabs/SettingsTab.qml
)
target_include_directories(keytap-core PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_compile_definitions(keytap-core PUBLIC
  KEYTAP_VERSION="${PROJECT_VERSION}"
  $<$<CONFIG:Release>:QT_NO_DEBUG_OUTPUT;QT_NO_INFO_OUTPUT>
)
target_link_libraries(keytap-core PUBLIC
  Qt6::Core
  Qt6::Gui
  Qt6::Quick
  Qt6::DBus
  Qt6::Network
  KF6::ConfigCore
  PkgConfig::LIBEVDEV
)
if(KEYTAP_ENABLE_IPO AND KEYTAP_IPO_SUPPORTED)
  set_target_properties(keytap-core PROPERTIES INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
endif()
if(UNIX AND NOT APPLE)
  target_compile_options(keytap-core PUBLIC
    $<$<AND:$<CONFIG:Release>,$<CXX_COMPILER_ID:GNU,Clang>>:-ffunction-sections;-fdata-sections>
  )
endif()

# 1. Privacy-first Qt6 + Kirigami UI, Wayland Floating Overlay & In-Process Key Pulse Monitor
add_executable(keytap-ui
  src/main.cpp
  src/GlobalShortcuts.hpp
  src/GlobalShortcuts.cpp
  assets/icons.qrc
)

target_link_libraries(keytap-ui PRIVATE
  keytap-core
  keytap-coreplugin
  Qt6::Widgets
  Qt6::QuickControls2
  KF6::CoreAddons
  KF6::I18n
  KF6::I18nQml
  KF6::Kirigami
  KF6::StatusNotifierItem
  KF6::GlobalAccel
  LayerShellQt::Interface
)
if(KEYTAP_ENABLE_IPO AND KEYTAP_IPO_SUPPORTED)
  set_target_properties(keytap-ui PROPERTIES INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
endif()
if(UNIX AND NOT APPLE)
  target_link_options(keytap-ui PRIVATE
    $<$<AND:$<CONFIG:Release>,$<CXX_COMPILER_ID:GNU,Clang>>:-Wl,--gc-sections>
  )
endif()

install(TARGETS keytap-ui ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
install(PROGRAMS org.kde.keytap.desktop DESTINATION ${KDE_INSTALL_APPDIR})
install(FILES assets/icons/org.kde.keytap.svg DESTINATION ${KDE_INSTALL_ICONDIR}/hicolor/scalable/apps)
install(FILES assets/icons/org.kde.keytap.png DESTINATION ${KDE_INSTALL_ICONDIR}/hicolor/256x256/apps)

# 2. Optional Plasma 6 Plasmoid Applet wrappers
plasma_install_package(plasmoids/applet org.kde.keytap.applet)
plasma_install_package(plasmoids/strikes org.kde.keytap.strikes)
plasma_install_package(plasmoids/character org.kde.keytap.character)

# 3. Test-only binaries (never installed; skipped when BUILD_TESTING=OFF or KEYTAP_BUILD_TESTS=OFF)
if(BUILD_TESTING AND KEYTAP_BUILD_TESTS)
  find_package(Qt6 6.7 QUIET COMPONENTS Test)
  if(Qt6Test_FOUND)
    enable_testing()

    add_executable(keytap-tests
      tests/TestGamificationEngine.cpp
    )
    target_link_libraries(keytap-tests PRIVATE
      keytap-core
      Qt6::Test
    )
    add_test(NAME keytap-tests COMMAND keytap-tests)
    set_tests_properties(keytap-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    add_executable(keytap-ipc-tests
      tests/TestIpcAndShortcuts.cpp
      src/GlobalShortcuts.hpp
      src/GlobalShortcuts.cpp
    )
    target_link_libraries(keytap-ipc-tests PRIVATE
      keytap-core
      Qt6::Test
      Qt6::Widgets
      KF6::I18n
      KF6::GlobalAccel
    )
    add_test(NAME keytap-ipc-tests COMMAND keytap-ipc-tests)
    set_tests_properties(keytap-ipc-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    add_executable(keytap-smoke-test
      tests/SmokeTest.cpp
      assets/icons.qrc
    )
    target_link_libraries(keytap-smoke-test PRIVATE
      keytap-core
      keytap-coreplugin
      Qt6::Widgets
      Qt6::QuickControls2
      KF6::I18n
      KF6::I18nQml
      KF6::Kirigami
    )
    add_test(NAME keytap-smoke-test COMMAND keytap-smoke-test)
    set_tests_properties(keytap-smoke-test PROPERTIES
      ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
  endif()
endif()

feature_summary(WHAT ALL FATAL_ON_MISSING_REQUIRED_PACKAGES)
