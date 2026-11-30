#pragma once

#include <QString>

namespace dov {

/// Starts the overlay together with the desktop session, through an XDG
/// autostart entry (~/.config/autostart/discord-overlay.desktop), which every
/// freedesktop.org desktop honours.
class Autostart
{
public:
    /// Uses the user's autostart directory and the running executable.
    Autostart();
    /// For tests: explicit directory and command.
    Autostart(QString directory, QString command);

    bool isEnabled() const;
    /// Returns false if the entry could not be written or removed.
    bool setEnabled(bool enabled) const;

    QString entryPath() const;

private:
    QString m_directory;
    QString m_command;
};

} // namespace dov
