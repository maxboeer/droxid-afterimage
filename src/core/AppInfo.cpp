// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/AppInfo.h"

#include <QDir>
#include <QFile>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace afterimage::appinfo {

QString id()
{
    return QStringLiteral(AFTERIMAGE_APP_ID);
}

bool isFlatpak()
{
    // Flatpak mounts this file into every sandbox.
    static const bool sandboxed = QFile::exists(u"/.flatpak-info"_s);
    return sandboxed;
}

QString launchCommand()
{
    return isFlatpak() ? "flatpak run "_L1 + id() : u"droxid-afterimage"_s;
}

QString hostConfigDir()
{
    if (!isFlatpak())
        return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    // Flatpak passes the host's value on under another name.
    const QString host = qEnvironmentVariable("HOST_XDG_CONFIG_HOME");
    return host.isEmpty() ? QDir::homePath() + "/.config"_L1 : host;
}

} // namespace afterimage::appinfo
