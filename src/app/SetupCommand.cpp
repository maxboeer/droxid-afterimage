// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/SetupCommand.h"

#include "core/AppInfo.h"
#include "discord/injected/DiscordInstallation.h"

#include <QTextStream>

namespace afterimage {

namespace {

int forEachInstallation(bool configure)
{
    QTextStream out(stdout);
    const auto installations = DiscordInstallation::detect();
    if (installations.empty()) {
        out << "No Discord installation was found.\n";
        return 1;
    }

    int exitCode = 0;
    for (const auto &installation : installations) {
        QString error;
        const bool ok = configure ? installation->configureDebugPort(&error) : installation->unconfigureDebugPort(&error);
        out << installation->description() << ": ";
        if (!ok) {
            out << error << '\n';
            exitCode = 1;
            continue;
        }
        out << (configure ? "set up in " : "setup removed from ") << installation->flagsFilePath() << '\n';
    }

    if (configure && exitCode == 0) {
        out << "\nQuit Discord completely (also from the system tray) and start it again;\n"
               "the overlay connects by itself once Discord is running.\n"
               "\n"
               "What this changes: Discord now opens a DevTools port on 127.0.0.1 while it\n"
               "runs. The overlay needs it to read the call's video, but any program and any\n"
               "user on this computer could use the same port to control Discord. Undo with\n"
               "\""
            << appinfo::launchCommand() << " --remove-setup\".\n";
    }
    return exitCode;
}

} // namespace

int SetupCommand::configure()
{
    return forEachInstallation(true);
}

int SetupCommand::remove()
{
    return forEachInstallation(false);
}

} // namespace afterimage
