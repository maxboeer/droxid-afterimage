// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QString>

namespace afterimage {

/// Starts the overlay together with the desktop session, through an XDG
/// autostart entry (~/.config/autostart/<application id>.desktop), which every
/// freedesktop.org desktop honours.
class Autostart
{
public:
    /// Uses the user's autostart directory and the running executable (or,
    /// inside a Flatpak, the flatpak command that starts the application).
    Autostart();
    /// For tests: explicit directory and executable path.
    Autostart(QString directory, QString command);

    bool isEnabled() const;
    /// Returns false if the entry could not be written or removed.
    bool setEnabled(bool enabled) const;

    QString entryPath() const;

private:
    QString m_directory;
    QString m_command; ///< Executable path; empty means appinfo::launchCommand().
};

} // namespace afterimage
