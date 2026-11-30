// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QString>

/// Facts about the program itself that several places need to agree on.
namespace afterimage::appinfo {

/// The reverse-DNS application ID. It names the desktop entry, the icon, the
/// D-Bus service and the Flatpak, and must match all of them.
QString id();

/// True when running inside a Flatpak sandbox, where the host's files and
/// programs are only partly visible.
bool isFlatpak();

/// How a user (or a desktop entry) starts this program: "droxid-afterimage",
/// or "flatpak run <id>" inside a Flatpak.
QString launchCommand();

/// The directory the host keeps per-user configuration in (normally
/// ~/.config). Inside a Flatpak this is not the sandbox's own config
/// directory, which QStandardPaths would return.
QString hostConfigDir();

} // namespace afterimage::appinfo
