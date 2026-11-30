cmake_minimum_required(VERSION 3.25)
project(discord-overlay VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_AUTOMOC ON)

include(GNUInstallDirs)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Qml Quick Multimedia Network WebSockets Widgets)
qt_standard_project_setup(REQUIRES 6.8)

# Optional window-system integrations. Each one only adds an OverlayWindow
# subclass; the program still builds (with fewer backends) when one is missing.
find_package(LayerShellQt QUIET)
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(WaylandClient IMPORTED_TARGET wayland-client)
endif()

qt_add_executable(discord-overlay
    src/main.cpp

    src/app/Application.cpp          src/app/Application.h
    src/app/OverlayController.cpp    src/app/OverlayController.h
    src/app/SetupCommand.cpp         src/app/SetupCommand.h

    src/core/CallState.h
    src/core/Settings.cpp            src/core/Settings.h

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

    src/ui/TileModel.cpp             src/ui/TileModel.h
    src/ui/VideoFeed.cpp             src/ui/VideoFeed.h
)

if(LayerShellQt_FOUND)
    target_sources(discord-overlay PRIVATE
        src/overlay/LayerShellOverlayWindow.cpp src/overlay/LayerShellOverlayWindow.h)
    target_compile_definitions(discord-overlay PRIVATE DOV_HAVE_LAYERSHELL=1)
    target_link_libraries(discord-overlay PRIVATE LayerShellQt::Interface)
endif()
if(TARGET PkgConfig::WaylandClient)
    target_compile_definitions(discord-overlay PRIVATE DOV_HAVE_WAYLAND_CLIENT=1)
    target_link_libraries(discord-overlay PRIVATE PkgConfig::WaylandClient)
endif()

qt_add_qml_module(discord-overlay
    URI DiscordOverlay
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    QML_FILES
        src/ui/qml/Main.qml
        src/ui/qml/Tile.qml
        src/ui/qml/VideoLayer.qml
        src/ui/qml/Avatar.qml
        src/ui/qml/StatusBadge.qml
)

# The script InjectedDiscordSource evaluates inside the Discord client.
qt_add_resources(discord-overlay "agent"
    PREFIX "/discord-overlay"
    BASE src/discord/injected
    FILES src/discord/injected/agent.js)

target_include_directories(discord-overlay PRIVATE
    src
    # The generated QML type registration includes headers by bare file name.
    src/app src/ui)
target_compile_definitions(discord-overlay PRIVATE
    DOV_VERSION="${PROJECT_VERSION}"
    QT_NO_CAST_FROM_ASCII QT_NO_CAST_TO_ASCII QT_NO_KEYWORDS)
target_compile_options(discord-overlay PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(discord-overlay PRIVATE
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::Multimedia Qt6::Network Qt6::WebSockets Qt6::Widgets)

install(TARGETS discord-overlay RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES data/discord-overlay.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)

option(DOV_BUILD_MANUAL_TESTS "Build the manual test programs under tests/manual" OFF)
if(DOV_BUILD_MANUAL_TESTS)
    qt_add_executable(overlay-window-test
        tests/manual/overlay_window_test.cpp
        src/overlay/OverlayWindow.cpp          src/overlay/OverlayWindow.h
        src/overlay/OverlayWindowFactory.cpp   src/overlay/OverlayWindowFactory.h
        src/overlay/PlainOverlayWindow.cpp     src/overlay/PlainOverlayWindow.h
        src/overlay/X11OverlayWindow.cpp       src/overlay/X11OverlayWindow.h
        src/overlay/WaylandGlobals.cpp         src/overlay/WaylandGlobals.h)
    if(LayerShellQt_FOUND)
        target_sources(overlay-window-test PRIVATE
            src/overlay/LayerShellOverlayWindow.cpp src/overlay/LayerShellOverlayWindow.h)
        target_compile_definitions(overlay-window-test PRIVATE DOV_HAVE_LAYERSHELL=1)
        target_link_libraries(overlay-window-test PRIVATE LayerShellQt::Interface)
    endif()
    if(TARGET PkgConfig::WaylandClient)
        target_compile_definitions(overlay-window-test PRIVATE DOV_HAVE_WAYLAND_CLIENT=1)
        target_link_libraries(overlay-window-test PRIVATE PkgConfig::WaylandClient)
    endif()
    target_include_directories(overlay-window-test PRIVATE src)
    target_compile_definitions(overlay-window-test PRIVATE
        QT_NO_CAST_FROM_ASCII QT_NO_CAST_TO_ASCII QT_NO_KEYWORDS)
    target_compile_options(overlay-window-test PRIVATE -Wall -Wextra -Wpedantic)
    target_link_libraries(overlay-window-test PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick)

    qt_add_executable(fullscreen-window-test tests/manual/fullscreen_window_test.cpp)
    target_link_libraries(fullscreen-window-test PRIVATE Qt6::Core Qt6::Gui)
endif()

# Automated tests: `cmake -DBUILD_TESTING=ON`, then `ctest --test-dir <build>`.
option(BUILD_TESTING "Build the automated tests" OFF)
if(BUILD_TESTING)
    enable_testing()
    find_package(Qt6 REQUIRED COMPONENTS Test)

    # Each test compiles just the sources it exercises, so it stays
    # independent of the QML module and the window system.
    function(dov_add_test name)
        qt_add_executable(${name} tests/auto/${name}.cpp ${ARGN})
        target_include_directories(${name} PRIVATE src)
        target_compile_definitions(${name} PRIVATE QT_NO_KEYWORDS)
        target_link_libraries(${name} PRIVATE
            Qt6::Core Qt6::Gui Qt6::Qml Qt6::Multimedia Qt6::Network Qt6::WebSockets Qt6::Test)
        add_test(NAME ${name} COMMAND ${name})
        set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    endfunction()

    dov_add_test(tst_tilemodel src/ui/TileModel.cpp src/ui/TileModel.h)
    dov_add_test(tst_discordinstallation
        src/discord/injected/DiscordInstallation.cpp src/discord/injected/DiscordInstallation.h)
    dov_add_test(tst_agentserver src/discord/injected/AgentServer.cpp src/discord/injected/AgentServer.h)
    dov_add_test(tst_framedecodepipeline
        src/video/FrameDecodePipeline.cpp src/video/FrameDecodePipeline.h
        src/video/FrameDecoder.cpp src/video/FrameDecoder.h
        src/video/ImageFrameDecoder.cpp src/video/ImageFrameDecoder.h)
endif()
