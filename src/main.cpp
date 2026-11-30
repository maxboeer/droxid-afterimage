// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/Application.h"
#include "app/RemoteControl.h"
#include "app/SetupCommand.h"
#include "app/UnixSignals.h"
#include "core/AppInfo.h"
#include "overlay/OverlayWindowFactory.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>
#include <QScreen>
#include <QTextStream>

#include <algorithm>
#include <memory>
#include <span>
#include <string_view>

using namespace Qt::StringLiterals;

namespace {

/// The overlay backend decides which Qt platform plugin is loaded, so this one
/// option has to be read before QApplication (and its parser) can exist.
QString backendArgument(int argc, char **argv)
{
    constexpr std::string_view option = "--backend";
    const std::span<char *> arguments(argv, std::size_t(argc));
    for (std::size_t i = 1; i < arguments.size(); ++i) {
        const std::string_view argument(arguments[i]);
        if (argument == option && i + 1 < arguments.size())
            return QString::fromLocal8Bit(arguments[i + 1]);
        if (argument.starts_with(option) && argument.size() > option.size() && argument[option.size()] == '=') {
            const std::string_view value = argument.substr(option.size() + 1);
            return QString::fromLocal8Bit(value.data(), qsizetype(value.size()));
        }
    }
    return qEnvironmentVariable("DROXID_AFTERIMAGE_BACKEND");
}

/// True if the command line only asks for something that needs no window
/// system: help, the version, the Discord setup, or a message to the running
/// overlay. Those must also work from a console or a script without a
/// display, where constructing a QApplication would abort.
bool worksWithoutDisplay(int argc, char **argv)
{
    constexpr std::string_view options[] = {"-h",      "--help",         "--help-all",    "-v",       "--version",
                                            "--setup", "--remove-setup", "--toggle-edit", "--toggle", "--quit"};
    const std::span<char *> arguments(argv, std::size_t(argc));
    return std::any_of(arguments.begin() + 1, arguments.end(), [&options](const char *argument) {
        return std::find(std::begin(options), std::end(options), std::string_view(argument)) != std::end(options);
    });
}

} // namespace

int main(int argc, char **argv)
{
    using afterimage::OverlayWindowFactory;

    std::unique_ptr<QCoreApplication> app;
    if (worksWithoutDisplay(argc, argv)) {
        app = std::make_unique<QCoreApplication>(argc, argv);
    } else {
        OverlayWindowFactory::prepareEnvironment(OverlayWindowFactory::backendFromName(backendArgument(argc, argv)));
        app = std::make_unique<QApplication>(argc, argv);
        QApplication::setApplicationDisplayName(u"Droxid Afterimage"_s);
        QApplication::setDesktopFileName(afterimage::appinfo::id());
        QApplication::setWindowIcon(QIcon::fromTheme(afterimage::appinfo::id(), QIcon(u":/droxid-afterimage/icon.svg"_s)));
        // The overlay window is unmapped whenever there is nothing to show,
        // so closing the last window must not end the program.
        QApplication::setQuitOnLastWindowClosed(false);
    }
    QCoreApplication::setApplicationName(u"droxid-afterimage"_s);
    QCoreApplication::setApplicationVersion(QStringLiteral(AFTERIMAGE_VERSION));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        u"Shows the cameras and screen shares of a Discord voice call as a click-through overlay."_s);
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addOptions({
        {u"backend"_s, u"Overlay window technique: auto, layer-shell, x11, window."_s, u"name"_s, u"auto"_s},
        {u"source"_s, u"Where call data comes from: discord, mock."_s, u"name"_s, u"discord"_s},
        {u"mock-participants"_s, u"Number of fake participants (1 to 12) for --source mock."_s, u"count"_s, u"5"_s},
        {u"edit"_s, u"Start in move-and-resize mode."_s},
        {u"settings"_s, u"Open the settings window (of the running overlay, if there is one)."_s},
        {u"toggle-edit"_s, u"Tell the running overlay to start or stop move-and-resize mode, then exit."_s},
        {u"toggle"_s, u"Tell the running overlay to show or hide itself, then exit."_s},
        {u"quit"_s, u"Tell the running overlay to quit, then exit."_s},
        {u"instance"_s, u"Run or address a separate instance with this name (for development)."_s, u"name"_s},
        {u"setup"_s, u"Make Discord start with the DevTools port the overlay needs, then exit."_s},
        {u"remove-setup"_s, u"Undo --setup, then exit."_s},
        {u"debug-port"_s, u"Connect to Discord's DevTools on this port instead of detecting it."_s, u"port"_s},
        {u"self-test"_s, u"Show a generated test video from inside Discord instead of the real call."_s},
        {u"verbose"_s, u"Log capture statistics and details."_s},
        {u"config"_s, u"Use this settings file instead of the default one."_s, u"file"_s},
        {u"list-screens"_s, u"Print the names of the connected screens and exit."_s},
    });
    parser.process(*app);

    if (parser.isSet(u"list-screens"_s)) {
        QTextStream out(stdout);
        const auto screens = QGuiApplication::screens();
        for (const QScreen *screen : screens) {
            const QRect g = screen->geometry();
            out << screen->name() << "  " << g.width() << 'x' << g.height() << '+' << g.x() << '+' << g.y()
                << (screen == QGuiApplication::primaryScreen() ? "  (primary)" : "") << '\n';
        }
        return 0;
    }

    if (parser.isSet(u"setup"_s))
        return afterimage::SetupCommand::configure();
    if (parser.isSet(u"remove-setup"_s))
        return afterimage::SetupCommand::remove();

    // Commands for an overlay that is already running.
    const QString instanceName = parser.value(u"instance"_s);
    const std::pair<QString, QString> remoteCommands[] = {
        {u"toggle-edit"_s, u"ToggleEdit"_s}, {u"toggle"_s, u"ToggleOverlay"_s}, {u"quit"_s, u"Quit"_s}};
    for (const auto &[option, command] : remoteCommands) {
        if (!parser.isSet(option))
            continue;
        if (afterimage::RemoteControl::send(command, instanceName))
            return 0;
        QTextStream(stderr) << "Droxid Afterimage is not running.\n";
        return 1;
    }
    if (parser.isSet(u"settings"_s) && afterimage::RemoteControl::send(u"ShowSettings"_s, instanceName))
        return 0;

    afterimage::Application::Options options;
    options.sourceName = parser.value(u"source"_s);
    options.mockParticipants = parser.value(u"mock-participants"_s).toInt();
    options.startInEditMode = parser.isSet(u"edit"_s);
    options.openSettings = parser.isSet(u"settings"_s);
    if (parser.isSet(u"debug-port"_s)) {
        bool ok = false;
        const ushort port = parser.value(u"debug-port"_s).toUShort(&ok);
        if (!ok || port == 0) {
            QTextStream(stderr) << "--debug-port needs a port number between 1 and 65535.\n";
            return 2;
        }
        options.discord.debugPort = port;
    }
    options.discord.selfTest = parser.isSet(u"self-test"_s);
    options.discord.verbose = parser.isSet(u"verbose"_s);
    options.configPath = parser.value(u"config"_s);
    options.instanceName = instanceName;

    // There is no window to close, so make Ctrl+C and `kill` shut down cleanly.
    afterimage::UnixSignals signals;
    QObject::connect(&signals, &afterimage::UnixSignals::terminationRequested, app.get(), &QCoreApplication::quit);

    afterimage::Application application(std::move(options));
    if (!application.start()) {
        QTextStream(stderr) << application.errorText() << '\n';
        return 2;
    }
    return QCoreApplication::exec();
}
