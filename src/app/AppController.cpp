// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/AppController.h"

#include "core/AppInfo.h"
#include "discord/injected/DiscordInstallation.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QJSEngine>
#include <QKeySequence>
#include <QQmlEngine>
#include <QScreen>

using namespace Qt::StringLiterals;

namespace afterimage {

namespace {

AppController *s_instance = nullptr;

/// Runs @p action on every installed Discord; returns the first error.
template<typename Action>
QString forEachInstallation(Action action)
{
    const auto installations = DiscordInstallation::detect();
    if (installations.empty())
        return AppController::tr("No Discord installation was found.");
    for (const auto &installation : installations) {
        QString error;
        if (!action(*installation, &error))
            return error;
    }
    return {};
}

} // namespace

AppController::AppController(QObject *parent)
    : QObject(parent)
{
    s_instance = this;
    connect(qGuiApp, &QGuiApplication::screenAdded, this, &AppController::screensChanged);
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, &AppController::screensChanged);
    connect(qGuiApp, &QGuiApplication::primaryScreenChanged, this, &AppController::screensChanged);
}

AppController::~AppController()
{
    if (s_instance == this)
        s_instance = nullptr;
}

AppController *AppController::create(QQmlEngine *, QJSEngine *)
{
    Q_ASSERT(s_instance);
    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);
    return s_instance;
}

QString AppController::version() const
{
    return QCoreApplication::applicationVersion();
}

QString AppController::launchCommand() const
{
    return appinfo::launchCommand();
}

void AppController::setWindowBackend(const QString &name)
{
    if (m_windowBackend == name)
        return;
    m_windowBackend = name;
    Q_EMIT windowBackendChanged();
}

QStringList AppController::screenNames() const
{
    QStringList names;
    const auto screens = QGuiApplication::screens();
    for (const QScreen *screen : screens)
        names << screen->name();
    return names;
}

QString AppController::primaryScreenName() const
{
    const QScreen *primary = QGuiApplication::primaryScreen();
    return primary ? primary->name() : QString();
}

QString AppController::describeScreen(const QString &name) const
{
    const auto screens = QGuiApplication::screens();
    for (const QScreen *screen : screens) {
        if (screen->name() != name)
            continue;
        const QSize pixels = screen->size() * screen->devicePixelRatio();
        QString text = u"%1 (%2 × %3)"_s.arg(name).arg(pixels.width()).arg(pixels.height());
        const QString model = screen->model().trimmed();
        if (!model.isEmpty() && model != name)
            text = model + " · "_L1 + text;
        return text;
    }
    return name;
}

void AppController::setConnection(DiscordSource::Status status, const QString &text)
{
    ConnectionState state = ConnectionState::Disconnected;
    switch (status) {
    case DiscordSource::Status::Stopped:
    case DiscordSource::Status::WaitingForDiscord:
        state = ConnectionState::Disconnected;
        break;
    case DiscordSource::Status::Connecting:
        state = ConnectionState::Connecting;
        break;
    case DiscordSource::Status::Ready:
        state = ConnectionState::Connected;
        break;
    case DiscordSource::Status::Error:
        state = ConnectionState::NeedsAttention;
        break;
    }
    if (m_connectionState == state && m_connectionText == text)
        return;
    m_connectionState = state;
    m_connectionText = text;
    Q_EMIT connectionChanged();
}

bool AppController::discordFound() const
{
    return !DiscordInstallation::detect().empty();
}

bool AppController::discordSetUp() const
{
    const auto installations = DiscordInstallation::detect();
    return !installations.empty()
        && std::all_of(installations.cbegin(), installations.cend(),
                       [](const auto &installation) { return installation->isDebugPortConfigured(); });
}

QString AppController::setUpDiscord()
{
    const QString error = forEachInstallation(
        [](const DiscordInstallation &installation, QString *e) { return installation.configureDebugPort(e); });
    Q_EMIT discordSetupChanged();
    return error;
}

QString AppController::removeDiscordSetup()
{
    const QString error = forEachInstallation(
        [](const DiscordInstallation &installation, QString *e) { return installation.unconfigureDebugPort(e); });
    Q_EMIT discordSetupChanged();
    return error;
}

bool AppController::autostart() const
{
    return m_autostart.isEnabled();
}

void AppController::setAutostart(bool enabled)
{
    if (m_autostart.isEnabled() == enabled)
        return;
    if (!m_autostart.setEnabled(enabled))
        qWarning("could not change the autostart entry %s", qUtf8Printable(m_autostart.entryPath()));
    // Emitted even on failure, so a switch bound to the property snaps back.
    Q_EMIT autostartChanged();
}

void AppController::setGlobalShortcutsAvailable(bool available)
{
    if (m_globalShortcutsAvailable == available)
        return;
    m_globalShortcutsAvailable = available;
    Q_EMIT globalShortcutsChanged();
}

QString AppController::shortcutText(const QString &portableSequence) const
{
    return QKeySequence(portableSequence, QKeySequence::PortableText).toString(QKeySequence::NativeText);
}

QString AppController::shortcutFromKeyEvent(int key, int modifiers) const
{
    switch (key) {
    case Qt::Key_Control:
    case Qt::Key_Shift:
    case Qt::Key_Alt:
    case Qt::Key_AltGr:
    case Qt::Key_Meta:
    case Qt::Key_Super_L:
    case Qt::Key_Super_R:
    case Qt::Key_unknown:
    case 0:
        return {};
    default:
        break;
    }
    const auto relevant = Qt::KeyboardModifiers(modifiers)
        & (Qt::ControlModifier | Qt::ShiftModifier | Qt::AltModifier | Qt::MetaModifier);
    return QKeySequence(QKeyCombination(relevant, Qt::Key(key))).toString(QKeySequence::PortableText);
}

void AppController::setSettingsOpen(bool open)
{
    if (m_settingsOpen == open)
        return;
    m_settingsOpen = open;
    Q_EMIT settingsOpenChanged(open);
}

void AppController::openSettings()
{
    Q_EMIT settingsRequested();
}

void AppController::quit()
{
    QCoreApplication::quit();
}

} // namespace afterimage
