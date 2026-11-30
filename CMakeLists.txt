# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.25)
project(discord-overlay VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_AUTOMOC ON)
# A position-independent executable, so that address space layout
# randomisation covers the program's own code on every toolchain, not only on
# those that default to it.
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(GNUInstallDirs)

# The reverse-DNS application ID: the name of the desktop entry, the icon, the
# AppStream metadata, the D-Bus service and the Flatpak.
set(DOV_APP_ID "io.github.maxboeer.linux_discord_overlay")

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Multimedia Network WebSockets Widgets DBus)
qt_standard_project_setup(REQUIRES 6.8)

# Optional integrations: LayerShellQt and KGlobalAccel each add one subclass of
# an abstract base, wayland-client only enables the layer-shell detection. The
# program still builds, with fewer features, when one is missing.
find_package(LayerShellQt QUIET)
find_package(KF6GlobalAccel QUIET)
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(WaylandClient IMPORTED_TARGET wayland-client)
endif()

# Everything except main() lives in a library, so the tests can link the real
# code including the QML scene.
qt_add_library(dov STATIC
    src/app/AppController.cpp        src/app/AppController.h
    src/app/Application.cpp          src/app/Application.h
    src/app/Autostart.cpp            src/app/Autostart.h
    src/app/OverlayController.cpp    src/app/OverlayController.h
    src/app/RemoteControl.cpp        src/app/RemoteControl.h
    src/app/SetupCommand.cpp         src/app/SetupCommand.h
    src/app/UnixSignals.cpp          src/app/UnixSignals.h

    src/core/AppInfo.cpp             src/core/AppInfo.h
    src/core/CallState.h

    src/settings/SettingsGroup.cpp   src/settings/SettingsGroup.h
    src/settings/Settings.cpp        src/settings/Settings.h
    src/settings/LayoutSettings.h
    src/settings/AppearanceSettings.h
    src/settings/ParticipantSettings.h
    src/settings/VideoSettings.h
    src/settings/ShortcutSettings.h

    src/discord/DiscordSource.cpp    src/discord/DiscordSource.h
    src/discord/MockDiscordSource.cpp src/discord/MockDiscordSource.h
    src/discord/injected/AgentServer.cpp           src/discord/injected/AgentServer.h
    src/discord/injected/DevToolsClient.cpp        src/discord/injected/DevToolsClient.h
    src/discord/injected/DiscordInstallation.cpp   src/discord/injected/DiscordInstallation.h
    src/discord/injected/InjectedDiscordSource.cpp src/discord/injected/InjectedDiscordSource.h

    src/video/EncodedFrame.h
    src/video/FrameDecoder.cpp       src/video/FrameDecoder.h
    src/video/FrameDecodePipeline.cpp src/video/FrameDecodePipeline.h
    src/video/ImageFrameDecoder.cpp  src/video/ImageFrameDecoder.h
    src/video/FrameRouter.cpp        src/video/FrameRouter.h

    src/overlay/OverlayWindow.cpp          src/overlay/OverlayWindow.h
    src/overlay/OverlayWindowFactory.cpp   src/overlay/OverlayWindowFactory.h
    src/overlay/PlainOverlayWindow.cpp     src/overlay/PlainOverlayWindow.h
    src/overlay/X11OverlayWindow.cpp       src/overlay/X11OverlayWindow.h
    src/overlay/WaylandGlobals.cpp         src/overlay/WaylandGlobals.h

    src/shortcuts/GlobalShortcuts.cpp src/shortcuts/GlobalShortcuts.h

    src/ui/SettingsWindow.cpp        src/ui/SettingsWindow.h
    src/ui/TileModel.cpp             src/ui/TileModel.h
    src/ui/VideoFeed.cpp             src/ui/VideoFeed.h
)

if(LayerShellQt_FOUND)
    target_sources(dov PRIVATE
        src/overlay/LayerShellOverlayWindow.cpp src/overlay/LayerShellOverlayWindow.h)
    target_compile_definitions(dov PRIVATE DOV_HAVE_LAYERSHELL=1)
    target_link_libraries(dov PRIVATE LayerShellQt::Interface)
    # Older LayerShellQt (Debian 13: 6.3, Ubuntu 25.10: 6.4) lacks some setters
    # the overlay uses; LayerShellOverlayWindow.cpp falls back where it can.
    include(CheckCXXSourceCompiles)
    set(CMAKE_REQUIRED_LIBRARIES LayerShellQt::Interface)
    function(dov_check_layershell_call name call)
        check_cxx_source_compiles("
            #include <LayerShellQt/Window>
            int main() { LayerShellQt::Window::get(nullptr)->${call}; }"
            DOV_LAYERSHELL_HAS_${name})
        if(DOV_LAYERSHELL_HAS_${name})
            target_compile_definitions(dov PRIVATE DOV_LAYERSHELL_HAS_${name}=1)
        endif()
    endfunction()
    dov_check_layershell_call(DESIRED_SIZE "setDesiredSize(QSize())")
    dov_check_layershell_call(SET_SCREEN "setScreen(nullptr)")
    dov_check_layershell_call(ACTIVATE_ON_SHOW "setActivateOnShow(false)")
    unset(CMAKE_REQUIRED_LIBRARIES)
endif()
if(KF6GlobalAccel_FOUND)
    target_sources(dov PRIVATE
        src/shortcuts/KdeGlobalShortcuts.cpp src/shortcuts/KdeGlobalShortcuts.h)
    target_compile_definitions(dov PRIVATE DOV_HAVE_KGLOBALACCEL=1)
    target_link_libraries(dov PRIVATE KF6::GlobalAccel)
endif()
if(TARGET PkgConfig::WaylandClient)
    target_compile_definitions(dov PRIVATE DOV_HAVE_WAYLAND_CLIENT=1)
    target_link_libraries(dov PRIVATE PkgConfig::WaylandClient)
endif()

qt_add_qml_module(dov
    URI DiscordOverlay
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/DiscordOverlay
    DEPENDENCIES QtQuick QtMultimedia
    QML_FILES
        src/ui/qml/Main.qml
        src/ui/qml/EditChrome.qml
        src/ui/qml/EditButton.qml
        src/ui/qml/Tile.qml
        src/ui/qml/VideoLayer.qml
        src/ui/qml/Avatar.qml
        src/ui/qml/StatusBadge.qml
        src/ui/qml/settings/SettingsWindow.qml
        src/ui/qml/settings/SettingsPage.qml
        src/ui/qml/settings/SettingRow.qml
        src/ui/qml/settings/SectionHeader.qml
        src/ui/qml/settings/ValueSlider.qml
        src/ui/qml/settings/PixelSpinBox.qml
        src/ui/qml/settings/ColorChoice.qml
        src/ui/qml/settings/CornerPicker.qml
        src/ui/qml/settings/ShortcutField.qml
        src/ui/qml/settings/PositionPage.qml
        src/ui/qml/settings/AppearancePage.qml
        src/ui/qml/settings/PeoplePage.qml
        src/ui/qml/settings/VideoPage.qml
        src/ui/qml/settings/ShortcutsPage.qml
        src/ui/qml/settings/DiscordPage.qml
)

# The script InjectedDiscordSource evaluates inside the Discord client.
qt_add_resources(dov "agent"
    PREFIX "/discord-overlay"
    BASE src/discord/injected
    FILES src/discord/injected/agent.js)

# The icon is also compiled in, so the tray icon works without installation.
set_source_files_properties(data/icons/${DOV_APP_ID}.svg PROPERTIES QT_RESOURCE_ALIAS icon.svg)
qt_add_resources(dov "icon"
    PREFIX "/discord-overlay"
    FILES data/icons/${DOV_APP_ID}.svg)

target_include_directories(dov PUBLIC
    src
    # The generated QML type registration includes headers by bare file name.
    src/app src/ui src/settings)
target_compile_definitions(dov PUBLIC
    DOV_VERSION="${PROJECT_VERSION}"
    DOV_APP_ID="${DOV_APP_ID}"
    QT_NO_CAST_FROM_ASCII QT_NO_CAST_TO_ASCII QT_NO_KEYWORDS)
target_compile_options(dov PRIVATE -Wall -Wextra -Wpedantic)

# Compiler hardening. Distribution build systems pass most of these themselves;
# a plain CMake build (the .deb and .rpm packages, install.sh) would otherwise
# go without. PUBLIC, so the executables and tests are built the same way.
option(DOV_HARDENING "Build with compiler hardening flags" ON)
if(DOV_HARDENING)
    include(CheckCXXCompilerFlag)
    foreach(flag -fstack-protector-strong -fstack-clash-protection -fcf-protection)
        string(MAKE_C_IDENTIFIER "DOV_COMPILER_HAS${flag}" supported)
        check_cxx_compiler_flag(${flag} ${supported})
        if(${supported})
            target_compile_options(dov PUBLIC ${flag})
        endif()
    endforeach()
    # Bounds checks in the standard library's containers and string functions.
    # _FORTIFY_SOURCE needs optimisation, and is undefined first because some
    # distributions define it with another level.
    target_compile_definitions(dov PUBLIC _GLIBCXX_ASSERTIONS)
    target_compile_options(dov PUBLIC $<$<NOT:$<CONFIG:Debug>>:-U_FORTIFY_SOURCE;-D_FORTIFY_SOURCE=3>)
endif()
target_link_libraries(dov PUBLIC
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Multimedia Qt6::Network Qt6::WebSockets
    Qt6::Widgets Qt6::DBus)

# Qt's import scan only matters for static Qt. With a shared Qt the QML plugins
# are loaded at run time, and the Qt of Debian and Ubuntu has no link targets
# for them, which would make the scan warn about every module once per
# executable.
function(dov_skip_qml_import_scan target)
    if(QT6_IS_SHARED_LIBS_BUILD)
        set_target_properties(${target} PROPERTIES QT_QML_MODULE_NO_IMPORT_SCAN TRUE)
    endif()
endfunction()

qt_add_executable(discord-overlay src/main.cpp)
dov_skip_qml_import_scan(discord-overlay)
target_compile_options(discord-overlay PRIVATE -Wall -Wextra -Wpedantic)
# dovplugin carries the QML module's types and files of the static library.
target_link_libraries(discord-overlay PRIVATE dov dovplugin)

install(TARGETS discord-overlay RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES data/${DOV_APP_ID}.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES data/${DOV_APP_ID}.metainfo.xml DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
install(FILES data/icons/${DOV_APP_ID}.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/linux-discord-overlay)

option(DOV_BUILD_MANUAL_TESTS "Build the manual test programs under tests/manual" OFF)
if(DOV_BUILD_MANUAL_TESTS)
    qt_add_executable(overlay-window-test tests/manual/overlay_window_test.cpp)
    dov_skip_qml_import_scan(overlay-window-test)
    target_link_libraries(overlay-window-test PRIVATE dov)
    qt_add_executable(fullscreen-window-test tests/manual/fullscreen_window_test.cpp)
    target_link_libraries(fullscreen-window-test PRIVATE Qt6::Core Qt6::Gui)
endif()

# Automated tests: `cmake -DBUILD_TESTING=ON`, then `ctest --test-dir <build>`.
option(BUILD_TESTING "Build the automated tests" OFF)
if(BUILD_TESTING)
    enable_testing()
    find_package(Qt6 REQUIRED COMPONENTS Test QuickTest)

    function(dov_add_test name)
        qt_add_executable(${name} tests/auto/${name}.cpp)
        dov_skip_qml_import_scan(${name})
        target_link_libraries(${name} PRIVATE dov dovplugin Qt6::Test)
        add_test(NAME ${name} COMMAND ${name})
        # No display server, and the user's config directory is redirected
        # into the build tree.
        set_tests_properties(${name} PROPERTIES ENVIRONMENT
            "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/test-config")
    endfunction()

    dov_add_test(tst_tilemodel)
    dov_add_test(tst_discordinstallation)
    dov_add_test(tst_agentserver)
    dov_add_test(tst_framedecodepipeline)
    dov_add_test(tst_settings)
    dov_add_test(tst_autostart)
    dov_add_test(tst_editmode)
    dov_add_test(tst_remotecontrol)
endif()

# === Packaging =============================================================
# `cpack -G DEB` and `cpack -G RPM` in a Release build tree configured with
# -DCMAKE_INSTALL_PREFIX=/usr make an installable package for the distribution
# the build runs on. The distribution-specific dependency lists are in
# packaging/cpack/dependencies.cmake.

# Full RELRO, which distribution toolchains do by default but a plain build
# does not (lintian: hardening-no-bindnow).
target_link_options(discord-overlay PRIVATE -Wl,-z,relro,-z,now)
# qt_standard_project_setup() gives the installed binary $ORIGIN-relative run
# paths; the system Qt is found through the system library path.
set_target_properties(discord-overlay PROPERTIES INSTALL_RPATH "")
install(FILES data/discord-overlay.1 DESTINATION ${CMAKE_INSTALL_MANDIR}/man1)

set(CPACK_PACKAGE_NAME "linux-discord-overlay")
set(CPACK_PACKAGE_VENDOR "maxboeer")
set(CPACK_PACKAGE_CONTACT "maxboeer <maxboeer@users.noreply.github.com>")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/maxboeer/linux-discord-overlay")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "See the cameras of your voice call on top of your game")
# Wrapped at 80 columns because that is what the Debian description wants.
set(CPACK_PACKAGE_DESCRIPTION [[Discord Overlay shows the cameras and screen shares of everyone in your
Discord voice call as small tiles on top of whatever you are doing, including
full-screen games. The tiles are transparent to the mouse, so they never get in
the way. It works on KDE Plasma, Sway, Hyprland and other Wayland desktops with
layer-shell, and on X11.

This is an unofficial tool, not affiliated with or endorsed by Discord Inc. It
reads the video from the Discord desktop client running on the same computer,
which requires modifying the client. Discord's terms of service do not allow
that, so use it at your own risk.]])
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
set(CPACK_STRIP_FILES TRUE)
include(packaging/cpack/dependencies.cmake)
include(CPack)
