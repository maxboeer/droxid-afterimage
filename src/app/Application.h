#pragma once

#include "app/OverlayController.h"
#include "core/Settings.h"
#include "discord/DiscordSource.h"
#include "discord/injected/InjectedDiscordSource.h"
#include "video/FrameRouter.h"

#include <QObject>
#include <QQmlEngine>

#include <memory>

class QAction;
class QMenu;
class QSystemTrayIcon;

namespace dov {

class OverlayWindow;

/// Composition root: creates the Discord source, the overlay window and the
/// scene's data, and connects them. Nothing else knows about all three.
class Application : public QObject
{
    Q_OBJECT
public:
    struct Options {
        QString sourceName = QStringLiteral("discord"); ///< "discord" or "mock"
        int mockParticipants = 5;
        bool startInEditMode = false;
        InjectedDiscordSource::Options discord;
    };

    Application(Settings settings, Options options, QObject *parent = nullptr);
    ~Application() override;

    /// Creates the window and starts the source. Returns false if the
    /// requested source does not exist.
    bool start();

private:
    std::unique_ptr<DiscordSource> createSource() const;
    void applySettings();
    void setupTrayIcon();
    void onCallStateChanged(const CallState &state);
    void onSourceStatusChanged(DiscordSource::Status status, const QString &text);

    Settings m_settings;
    Options m_options;

    QQmlEngine m_engine;
    FrameRouter m_frameRouter;
    OverlayController m_controller;
    std::unique_ptr<OverlayWindow> m_window;
    std::unique_ptr<DiscordSource> m_source;

    std::unique_ptr<QMenu> m_trayMenu;
    QSystemTrayIcon *m_trayIcon = nullptr;
    QAction *m_showAction = nullptr;
    QAction *m_editAction = nullptr;
    DiscordSource::Status m_lastStatus = DiscordSource::Status::Stopped;
};

} // namespace dov
