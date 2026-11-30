// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/Autostart.h"
#include "discord/DiscordSource.h"

#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

class QJSEngine;
class QQmlEngine;

namespace afterimage {

/// What the user interface needs to know about, and may ask of, the program
/// and its surroundings, exposed to QML as the `App` singleton: the screens,
/// the connection to Discord and its one-time setup, start with the session,
/// and whether global shortcuts are available on this desktop.
///
/// Appearance and behaviour settings are not here but in Settings; the state
/// of the overlay itself is in OverlayController.
class AppController : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(App)
    QML_SINGLETON
    Q_PROPERTY(QString version READ version CONSTANT FINAL)
    Q_PROPERTY(QString launchCommand READ launchCommand CONSTANT FINAL)
    Q_PROPERTY(QString windowBackend READ windowBackend NOTIFY windowBackendChanged FINAL)
    Q_PROPERTY(QStringList screenNames READ screenNames NOTIFY screensChanged FINAL)
    Q_PROPERTY(QString primaryScreenName READ primaryScreenName NOTIFY screensChanged FINAL)
    Q_PROPERTY(ConnectionState connectionState READ connectionState NOTIFY connectionChanged FINAL)
    Q_PROPERTY(QString connectionText READ connectionText NOTIFY connectionChanged FINAL)
    Q_PROPERTY(bool discordFound READ discordFound NOTIFY discordSetupChanged FINAL)
    Q_PROPERTY(bool discordSetUp READ discordSetUp NOTIFY discordSetupChanged FINAL)
    Q_PROPERTY(bool autostart READ autostart WRITE setAutostart NOTIFY autostartChanged FINAL)
    Q_PROPERTY(bool globalShortcutsAvailable READ globalShortcutsAvailable NOTIFY globalShortcutsChanged FINAL)
    Q_PROPERTY(bool settingsOpen READ settingsOpen NOTIFY settingsOpenChanged FINAL)
public:
    enum class ConnectionState {
        Disconnected, ///< Discord is not running or not reachable.
        Connecting,
        Connected,
        NeedsAttention, ///< The user has to do something; see connectionText.
    };
    Q_ENUM(ConnectionState)

    /// Not default-constructible, so that the QML engine uses create() and
    /// with it the instance owned by the application.
    explicit AppController(QObject *parent);
    ~AppController() override;
    static AppController *create(QQmlEngine *qmlEngine, QJSEngine *jsEngine);

    QString version() const;
    /// The command that starts this program, for texts that tell the user
    /// what to bind to a key ("droxid-afterimage" or "flatpak run <id>").
    QString launchCommand() const;

    /// Name of the overlay window technique in use, for the "About" text.
    QString windowBackend() const { return m_windowBackend; }
    void setWindowBackend(const QString &name);

    QStringList screenNames() const;
    QString primaryScreenName() const;
    /// "DP-2 (2560 × 1440)" style text for a screen name.
    Q_INVOKABLE QString describeScreen(const QString &name) const;

    ConnectionState connectionState() const { return m_connectionState; }
    QString connectionText() const { return m_connectionText; }
    void setConnection(DiscordSource::Status status, const QString &text);

    /// Whether a Discord installation exists on this machine.
    bool discordFound() const;
    /// Whether Discord is set up to open the port the overlay connects to.
    bool discordSetUp() const;
    /// Sets Discord up (see SetupCommand). Returns an empty string on success,
    /// otherwise the error to show. Takes effect when Discord is restarted.
    Q_INVOKABLE QString setUpDiscord();
    Q_INVOKABLE QString removeDiscordSetup();

    bool autostart() const;
    void setAutostart(bool enabled);

    bool globalShortcutsAvailable() const { return m_globalShortcutsAvailable; }
    void setGlobalShortcutsAvailable(bool available);
    /// Human readable form of a portable key sequence ("Meta+Alt+O").
    Q_INVOKABLE QString shortcutText(const QString &portableSequence) const;
    /// The portable key sequence for a key press, or "" if the press is not a
    /// complete shortcut yet (only modifiers held).
    Q_INVOKABLE QString shortcutFromKeyEvent(int key, int modifiers) const;

    bool settingsOpen() const { return m_settingsOpen; }
    void setSettingsOpen(bool open);

    Q_INVOKABLE void openSettings();
    Q_INVOKABLE void quit();

Q_SIGNALS:
    void windowBackendChanged();
    void screensChanged();
    void connectionChanged();
    void discordSetupChanged();
    void autostartChanged();
    void globalShortcutsChanged();
    void settingsOpenChanged(bool open);
    void settingsRequested();

private:
    Autostart m_autostart;
    QString m_windowBackend;
    ConnectionState m_connectionState = ConnectionState::Disconnected;
    QString m_connectionText;
    bool m_globalShortcutsAvailable = false;
    bool m_settingsOpen = false;
};

} // namespace afterimage
