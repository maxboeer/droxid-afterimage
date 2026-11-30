// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/Application.h"

#include "core/AppInfo.h"
#include "discord/MockDiscordSource.h"
#include "overlay/OverlayWindow.h"
#include "overlay/OverlayWindowFactory.h"

#include <QAction>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QLoggingCategory>
#include <QMenu>
#include <QSystemTrayIcon>
#include <QtMath>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcApp, "afterimage.app")

namespace afterimage {

namespace {

OverlayPlacement placementOf(const LayoutSettings &layout)
{
    OverlayPlacement placement;
    switch (layout.corner()) {
    case LayoutSettings::Corner::TopLeft:
        placement.corner = Qt::TopLeftCorner;
        break;
    case LayoutSettings::Corner::TopRight:
        placement.corner = Qt::TopRightCorner;
        break;
    case LayoutSettings::Corner::BottomLeft:
        placement.corner = Qt::BottomLeftCorner;
        break;
    case LayoutSettings::Corner::BottomRight:
        placement.corner = Qt::BottomRightCorner;
        break;
    }
    placement.margin = QPoint(layout.marginX(), layout.marginY());
    placement.screenName = layout.screenName();
    return placement;
}

const QString editLayoutAction = u"edit-layout"_s;
const QString toggleOverlayAction = u"toggle-overlay"_s;

/// Stand-in participants shown while arranging or configuring the overlay
/// outside a call, so there is something to look at.
CallState previewCall()
{
    CallState call;
    call.inCall = true;
    call.channelName = Application::tr("Preview");
    const QString names[] = {Application::tr("You"), Application::tr("Alex"), Application::tr("Sam")};
    for (int i = 0; i < 3; ++i) {
        Participant participant;
        participant.id = u"preview-%1"_s.arg(i);
        participant.displayName = names[i];
        participant.isSelf = i == 0;
        participant.speaking = i == 1;
        participant.muted = i == 2;
        call.participants.append(participant);
    }
    return call;
}

} // namespace

Application::Application(Options options, QObject *parent)
    : QObject(parent)
    , m_options(std::move(options))
    , m_settings(m_options.configPath.isEmpty() ? Settings::defaultFilePath() : m_options.configPath)
    , m_controller(nullptr)
    , m_app(nullptr)
    , m_settingsWindow(&m_engine)
    , m_remote(m_options.instanceName)
{
}

Application::~Application()
{
    if (m_source)
        m_source->stop();
}

bool Application::start()
{
    switch (m_remote.registerInstance()) {
    case RemoteControl::Registration::Registered:
        break;
    case RemoteControl::Registration::AlreadyRunning:
        m_errorText = tr("Droxid Afterimage is already running. Use its tray icon, or \"%1 --settings\".")
                          .arg(appinfo::launchCommand());
        return false;
    case RemoteControl::Registration::Unavailable:
        // Still usable through the tray icon; only the commands for a running
        // overlay and the single-instance check are lost.
        qCWarning(lcApp) << "no D-Bus session bus: commands such as --toggle-edit will not reach this overlay";
        break;
    }
    m_source = createSource();
    if (!m_source) {
        m_errorText = tr("Unknown source \"%1\".").arg(m_options.sourceName);
        return false;
    }

    m_controller.setEditMode(m_options.startInEditMode);

    m_window = OverlayWindowFactory::create(&m_engine);
    m_app.setWindowBackend(m_window->backendName());
    m_window->setInteractive(m_controller.editMode());
    applyPlacement();
    applyCaptureOptions();
    applyTiles();
    connect(m_settings.layout(), &SettingsGroup::changed, this, &Application::applyPlacement);
    connect(m_settings.layout(), &SettingsGroup::changed, this, &Application::applyCaptureOptions);
    connect(m_settings.video(), &SettingsGroup::changed, this, &Application::applyCaptureOptions);
    connect(m_settings.participants(), &SettingsGroup::changed, this, &Application::applyCaptureOptions);
    connect(m_settings.participants(), &SettingsGroup::changed, this, &Application::applyTiles);
    m_window->initialize(QUrl(u"qrc:/qt/qml/DroxidAfterimage/src/ui/qml/Main.qml"_s));
    connect(&m_controller, &OverlayController::editModeChanged, m_window.get(), &OverlayWindow::setInteractive);
    connect(&m_controller, &OverlayController::editModeChanged, this, &Application::applyTiles);

    // In edit mode the scene fills the screen; it has to know how large that is.
    const auto updateEditArea = [this] { m_controller.setEditArea(m_window->screenSize()); };
    connect(m_window.get(), &OverlayWindow::screenSizeChanged, this, updateEditArea);
    updateEditArea();

    connect(&m_remote, &RemoteControl::toggleEditRequested, &m_controller, &OverlayController::toggleEditMode);
    connect(&m_remote, &RemoteControl::toggleOverlayRequested, this, [this] { setOverlayShown(!m_overlayShown); });
    connect(&m_remote, &RemoteControl::settingsRequested, &m_app, &AppController::openSettings);
    connect(&m_remote, &RemoteControl::quitRequested, qApp, &QCoreApplication::quit, Qt::QueuedConnection);

    m_shortcuts = GlobalShortcuts::create();
    m_app.setGlobalShortcutsAvailable(m_shortcuts != nullptr);
    if (m_shortcuts) {
        qCInfo(lcApp).noquote() << "global shortcuts through" << m_shortcuts->backendName();
        connect(m_shortcuts.get(), &GlobalShortcuts::activated, this, [this](const QString &action) {
            if (action == editLayoutAction)
                m_controller.toggleEditMode();
            else if (action == toggleOverlayAction)
                setOverlayShown(!m_overlayShown);
        });
        // Keep the settings in step when the user rebinds a shortcut in the
        // desktop's own shortcut settings.
        connect(m_shortcuts.get(), &GlobalShortcuts::shortcutChangedExternally, this,
                [this](const QString &action, const QKeySequence &sequence) {
                    const QString text = sequence.toString(QKeySequence::PortableText);
                    if (action == editLayoutAction)
                        m_settings.shortcuts()->setEditLayout(text);
                    else if (action == toggleOverlayAction)
                        m_settings.shortcuts()->setToggleOverlay(text);
                });
        connect(m_settings.shortcuts(), &SettingsGroup::changed, this, &Application::applyShortcuts);
        applyShortcuts();
    }

    connect(&m_app, &AppController::settingsRequested, &m_settingsWindow, &SettingsWindow::show);
    connect(&m_settingsWindow, &SettingsWindow::openChanged, &m_app, &AppController::setSettingsOpen);
    connect(&m_app, &AppController::settingsOpenChanged, this, &Application::applyTiles);

    connect(m_source.get(), &DiscordSource::callStateChanged, this, &Application::onCallStateChanged);
    connect(m_source.get(), &DiscordSource::statusChanged, this, &Application::onSourceStatusChanged);
    connect(m_source.get(), &DiscordSource::videoFrame, &m_frameRouter, &FrameRouter::deliver);

    setupTrayIcon();

    m_window->setOverlayEnabled(m_overlayShown);
    m_source->start();
    if (m_options.openSettings)
        m_app.openSettings();
    return true;
}

std::unique_ptr<DiscordSource> Application::createSource() const
{
    if (m_options.sourceName == "discord"_L1)
        return std::make_unique<InjectedDiscordSource>(m_options.discord);
    if (m_options.sourceName == "mock"_L1)
        return std::make_unique<MockDiscordSource>(m_options.mockParticipants);
    return nullptr;
}

void Application::applyPlacement()
{
    m_window->setPlacement(placementOf(*m_settings.layout()));
}

void Application::applyCaptureOptions()
{
    const VideoSettings &video = *m_settings.video();
    const ParticipantSettings &participants = *m_settings.participants();

    // A tile is tileWidth logical pixels wide. Capturing much more than its
    // size in device pixels only costs CPU time inside Discord.
    const double tilePixels = m_settings.layout()->tileWidth() * qGuiApp->devicePixelRatio();
    const int box = qCeil(tilePixels * video.resolutionScale());

    CaptureOptions capture;
    capture.maxWidth = box;
    capture.maxHeight = box;
    capture.framesPerSecond = video.framesPerSecond();
    capture.quality = video.quality();
    capture.includeSelf = participants.showSelf();
    capture.includeScreens = participants.showScreenShares();
    capture.keepVideoWhileHidden = video.keepVideoWhileHidden();
    m_source->setCaptureOptions(capture);
}

void Application::applyShortcuts()
{
    const auto sequence = [](const QString &portable) { return QKeySequence(portable, QKeySequence::PortableText); };
    m_shortcuts->setShortcut(editLayoutAction, tr("Move and resize the overlay"),
                             sequence(m_settings.shortcuts()->editLayout()));
    m_shortcuts->setShortcut(toggleOverlayAction, tr("Show or hide the overlay"),
                             sequence(m_settings.shortcuts()->toggleOverlay()));
}

void Application::setOverlayShown(bool shown)
{
    m_overlayShown = shown;
    m_window->setOverlayEnabled(shown);
    if (m_showAction)
        m_showAction->setChecked(shown);
}

void Application::applyTiles()
{
    const ParticipantSettings &participants = *m_settings.participants();

    CallState shown = m_call;
    if (!shown.inCall && previewWanted())
        shown = previewCall();
    if (!participants.showSelf())
        shown.participants.removeIf([](const Participant &p) { return p.isSelf; });
    if (!participants.showScreenShares()) {
        for (Participant &participant : shown.participants)
            participant.streams.removeIf([](const VideoStream &s) { return s.kind == StreamKind::Screen; });
    }

    m_controller.tiles()->setShowParticipantsWithoutVideo(participants.showWithoutVideo());
    m_controller.tiles()->setCallState(shown);
    m_frameRouter.setLiveStreams(m_controller.tiles()->streamKeys());
}

bool Application::previewWanted() const
{
    return m_controller.editMode() || m_app.settingsOpen();
}

void Application::setupTrayIcon()
{
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        qCInfo(lcApp).noquote() << "no system tray available; quit with" << appinfo::launchCommand()
                                << "--quit, SIGTERM or Ctrl+C";
        return;
    }

    m_trayMenu = std::make_unique<QMenu>();
    m_showAction = m_trayMenu->addAction(tr("Show overlay"));
    m_showAction->setCheckable(true);
    m_showAction->setChecked(true);
    connect(m_showAction, &QAction::toggled, this, &Application::setOverlayShown);

    m_editAction = m_trayMenu->addAction(QIcon::fromTheme(u"transform-move"_s), tr("Move and resize…"));
    m_editAction->setCheckable(true);
    m_editAction->setChecked(m_controller.editMode());
    connect(m_editAction, &QAction::toggled, &m_controller, &OverlayController::setEditMode);
    connect(&m_controller, &OverlayController::editModeChanged, m_editAction, &QAction::setChecked);

    m_trayMenu->addSeparator();
    connect(m_trayMenu->addAction(QIcon::fromTheme(u"configure"_s), tr("Settings…")), &QAction::triggered, &m_app,
            &AppController::openSettings);
    m_trayMenu->addSeparator();
    connect(m_trayMenu->addAction(QIcon::fromTheme(u"application-exit"_s), tr("Quit")), &QAction::triggered, qApp,
            &QCoreApplication::quit);

    m_trayIcon = std::make_unique<QSystemTrayIcon>(QGuiApplication::windowIcon());
    m_trayIcon->setContextMenu(m_trayMenu.get());
    m_trayIcon->setToolTip(tr("Droxid Afterimage"));
    connect(m_trayIcon.get(), &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger)
            m_showAction->toggle();
    });
    m_trayIcon->show();
}

void Application::onCallStateChanged(const CallState &state)
{
    m_call = state;
    applyTiles();
}

void Application::onSourceStatusChanged(DiscordSource::Status status, const QString &text)
{
    qCInfo(lcApp).noquote() << "source" << m_source->name() << "status:" << status << text;

    // Only problems the user has to act on are shown in the overlay itself;
    // "Discord is not running" is a normal state and stays silent.
    const bool isError = status == DiscordSource::Status::Error;
    m_controller.setStatusText(isError ? text : QString());
    m_app.setConnection(status, text);

    if (m_trayIcon) {
        m_trayIcon->setToolTip(text.isEmpty() ? tr("Droxid Afterimage") : tr("Droxid Afterimage: %1").arg(text));
        if (isError && m_lastStatus != DiscordSource::Status::Error)
            m_trayIcon->showMessage(tr("Droxid Afterimage"), text, QSystemTrayIcon::Warning);
    }
    m_lastStatus = status;
}

} // namespace afterimage
