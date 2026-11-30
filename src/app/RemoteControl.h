// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QString>

namespace afterimage {

/// Lets other processes talk to the running overlay over the D-Bus session
/// bus. It serves two purposes: only one overlay runs per session, and
/// `droxid-afterimage --toggle-edit` (and friends) reach that instance, which
/// gives every desktop a way to bind the overlay's actions to keys in its own
/// shortcut settings.
class RemoteControl : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", AFTERIMAGE_APP_ID ".Control")
public:
    /// @param instanceName distinguishes deliberately separate instances
    ///        (development, tests); empty for the normal one.
    explicit RemoteControl(const QString &instanceName = {}, QObject *parent = nullptr);

    enum class Registration {
        Registered, ///< This is now the instance other processes reach.
        AlreadyRunning, ///< Another overlay owns the name.
        Unavailable, ///< There is no session bus; remote commands will not work.
    };

    /// Claims the bus name and exports this object.
    Registration registerInstance();

    /// Asks the running overlay to perform @p command, one of the slot names
    /// below. Returns false if no overlay is running.
    static bool send(const QString &command, const QString &instanceName = {});

    /// The bus name an instance claims.
    static QString serviceName(const QString &instanceName = {});

public Q_SLOTS:
    Q_SCRIPTABLE void ToggleEdit() { Q_EMIT toggleEditRequested(); }
    Q_SCRIPTABLE void ToggleOverlay() { Q_EMIT toggleOverlayRequested(); }
    Q_SCRIPTABLE void ShowSettings() { Q_EMIT settingsRequested(); }
    Q_SCRIPTABLE void Quit() { Q_EMIT quitRequested(); }

Q_SIGNALS:
    void toggleEditRequested();
    void toggleOverlayRequested();
    void settingsRequested();
    void quitRequested();

private:
    QString m_serviceName;
};

} // namespace afterimage
