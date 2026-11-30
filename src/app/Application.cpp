#include "app/Application.h"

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

Q_LOGGING_CATEGORY(lcApp, "dov.app")

namespace dov {

Application::Application(Settings settings, Options options, QObject *parent)
    : QObject(parent)
    , m_settings(std::move(settings))
    , m_options(std::move(options))
    , m_controller(nullptr)
{
}

Application::~Application()
{
    if (m_source)
        m_source->stop();
}

bool Application::start()
{
    m_source = createSource();
    if (!m_source) {
        qCCritical(lcApp) << "unknown source:" << m_options.sourceName;
        return false;
    }

    applySettings();
    m_controller.setEditMode(m_options.startInEditMode);

    m_window = OverlayWindowFactory::create(&m_engine);
    m_window->setPlacement(m_settings.placement);
    m_window->setInteractive(m_controller.editMode());
    m_window->initialize(QUrl(u"qrc:/qt/qml/DiscordOverlay/src/ui/qml/Main.qml"_s));
    connect(&m_controller, &OverlayController::editModeChanged, m_window.get(), &OverlayWindow::setInteractive);

    connect(m_source.get(), &DiscordSource::callStateChanged, this, &Application::onCallStateChanged);
    connect(m_source.get(), &DiscordSource::statusChanged, this, &Application::onSourceStatusChanged);
    connect(m_source.get(), &DiscordSource::videoFrame, &m_frameRouter, &FrameRouter::deliver);

    setupTrayIcon();

    m_window->setOverlayEnabled(true);
    m_source->start();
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

void Application::applySettings()
{
    m_controller.setTileWidth(m_settings.tileWidth);
    m_controller.setColumns(m_settings.columns);
    m_controller.setSpacing(m_settings.spacing);
    m_controller.setTileOpacity(m_settings.opacity);
    m_controller.setShowNames(m_settings.showNames);
    m_controller.tiles()->setShowParticipantsWithoutVideo(m_settings.showParticipantsWithoutVideo);

    // A tile is tileWidth logical pixels wide. Capturing more than its size
    // in device pixels only costs CPU in Discord, so ask for exactly that,
    // within the configured ceiling.
    const int tilePixels = qCeil(m_settings.tileWidth * qGuiApp->devicePixelRatio());
    CaptureOptions capture = m_settings.capture;
    capture.maxWidth = qMin(capture.maxWidth, tilePixels);
    capture.maxHeight = qMin(capture.maxHeight, tilePixels);
    m_source->setCaptureOptions(capture);
}

void Application::setupTrayIcon()
{
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        qCInfo(lcApp) << "no system tray available; quit with SIGTERM or Ctrl+C";
        return;
    }

    m_trayMenu = std::make_unique<QMenu>();
    m_showAction = m_trayMenu->addAction(tr("Show overlay"));
    m_showAction->setCheckable(true);
    m_showAction->setChecked(true);
    connect(m_showAction, &QAction::toggled, this, [this](bool on) { m_window->setOverlayEnabled(on); });

    m_editAction = m_trayMenu->addAction(tr("Let the overlay take mouse input"));
    m_editAction->setCheckable(true);
    m_editAction->setChecked(m_controller.editMode());
    connect(m_editAction, &QAction::toggled, &m_controller, &OverlayController::setEditMode);

    m_trayMenu->addSeparator();
    connect(m_trayMenu->addAction(tr("Quit")), &QAction::triggered, qApp, &QCoreApplication::quit);

    QIcon icon = QIcon::fromTheme(u"camera-web"_s);
    if (icon.isNull())
        icon = QIcon::fromTheme(u"video-display"_s);
    m_trayIcon = new QSystemTrayIcon(icon, this);
    m_trayIcon->setContextMenu(m_trayMenu.get());
    m_trayIcon->setToolTip(tr("Discord Overlay"));
    connect(m_trayIcon, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger)
            m_showAction->toggle();
    });
    m_trayIcon->show();
}

void Application::onCallStateChanged(const CallState &state)
{
    m_controller.tiles()->setCallState(state);
    m_frameRouter.retainOnly(m_controller.tiles()->streamKeys());
}

void Application::onSourceStatusChanged(DiscordSource::Status status, const QString &text)
{
    qCInfo(lcApp).noquote() << "source" << m_source->name() << "status:" << status << text;

    // Only problems the user has to act on are shown in the overlay itself;
    // "Discord is not running" is a normal state and stays silent.
    const bool isError = status == DiscordSource::Status::Error;
    m_controller.setStatusText(isError ? text : QString());

    if (m_trayIcon) {
        m_trayIcon->setToolTip(text.isEmpty() ? tr("Discord Overlay") : tr("Discord Overlay: %1").arg(text));
        if (isError && m_lastStatus != DiscordSource::Status::Error)
            m_trayIcon->showMessage(tr("Discord Overlay"), text, QSystemTrayIcon::Warning);
    }
    m_lastStatus = status;
}

} // namespace dov
