// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/AppController.h"
#include "app/OverlayController.h"
#include "app/RemoteControl.h"
#include "core/CallState.h"
#include "settings/Settings.h"
#include "shortcuts/GlobalShortcuts.h"
#include "ui/SettingsWindow.h"
#include "discord/DiscordSource.h"
#include "discord/injected/InjectedDiscordSource.h"
#include "video/FrameRouter.h"

#include <QObject>
#include <QQmlEngine>
#include <QSystemTrayIcon>

#include <memory>

class QAction;
class QMenu;

namespace afterimage {

class OverlayWindow;

/// Composition root: owns the settings, the Discord source, the overlay
/// window with its scene data, the settings window, the remote control, the
/// global shortcuts and the tray icon, and connects them. Nothing else knows
/// about all of them.
class Application : public QObject
{
    Q_OBJECT
public:
    struct Options {
        QString sourceName = QStringLiteral("discord"); ///< "discord" or "mock"
        int mockParticipants = 5;
        bool startInEditMode = false;
        bool openSettings = false; ///< Show the settings window at start-up.
        InjectedDiscordSource::Options discord;
        /// Config file to use; empty means Settings::defaultFilePath().
        QString configPath;
        /// Runs as a separate, named instance next to the normal one.
        QString instanceName;
    };

    explicit Application(Options options, QObject *parent = nullptr);
    ~Application() override;

    /// Creates the window and starts the source. Returns false, with a
    /// message in errorText(), if another overlay is already running or the
    /// requested source does not exist.
    bool start();
    QString errorText() const { return m_errorText; }

private:
    std::unique_ptr<DiscordSource> createSource() const;
    void setupTrayIcon();
    void onCallStateChanged(const CallState &state);
    void onSourceStatusChanged(DiscordSource::Status status, const QString &text);

    // Each applies one aspect of the settings to the running program and is
    // called at start-up and whenever a setting it depends on changes.
    void applyPlacement();
    void applyCaptureOptions();
    void applyTiles();
    void applyShortcuts();

    void setOverlayShown(bool shown);

    /// Whether stand-in tiles are shown because there is no call but the user
    /// is arranging or configuring the overlay and needs to see something.
    bool previewWanted() const;

    Options m_options;
    Settings m_settings;
    CallState m_call; ///< The call as the source reported it, unfiltered.

    QQmlEngine m_engine;
    FrameRouter m_frameRouter;
    OverlayController m_controller;
    AppController m_app;
    SettingsWindow m_settingsWindow;
    RemoteControl m_remote;
    std::unique_ptr<GlobalShortcuts> m_shortcuts;
    QString m_errorText;
    bool m_overlayShown = true;
    std::unique_ptr<OverlayWindow> m_window;
    std::unique_ptr<DiscordSource> m_source;

    std::unique_ptr<QMenu> m_trayMenu;
    std::unique_ptr<QSystemTrayIcon> m_trayIcon;
    QAction *m_showAction = nullptr;
    QAction *m_editAction = nullptr;
    DiscordSource::Status m_lastStatus = DiscordSource::Status::Stopped;
};

} // namespace afterimage
