// SPDX-License-Identifier: GPL-3.0-or-later
#include "discord/injected/InjectedDiscordSource.h"

#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLoggingCategory>

#include <chrono>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

Q_LOGGING_CATEGORY(lcInjected, "afterimage.discord")

namespace afterimage {

namespace {

constexpr int protocolVersion = 1;
constexpr auto reinjectAfter = 10s;

// Limits on what the agent can make the overlay hold or draw. Discord itself
// allows 99 people in a voice channel and 25 with video.
constexpr qsizetype maxParticipants = 128;
constexpr qsizetype maxStreamsPerParticipant = 4;
constexpr qsizetype maxNameLength = 128;
constexpr qsizetype maxKeyLength = 256;
constexpr qsizetype maxLogLength = 2000;

bool isDiscordHost(const QString &host)
{
    static const QLatin1StringView domains[] = {"discord.com"_L1, "discordapp.com"_L1, "discordapp.net"_L1};
    return std::any_of(std::begin(domains), std::end(domains), [&host](QLatin1StringView domain) {
        return host == domain || host.endsWith(u'.' + domain);
    });
}

/// The client's main window, as opposed to pop-outs, activities and workers.
bool isDiscordMainPage(const DevToolsTarget &target)
{
    if (target.type != "page"_L1)
        return false;
    const QString host = target.url.host();
    if (host != "discord.com"_L1 && !host.endsWith(".discord.com"_L1))
        return false;
    const QString path = target.url.path();
    return !path.startsWith("/popout"_L1) && !path.startsWith("/overlay"_L1);
}

/// The debugger address must be the endpoint we asked: the script sent to it
/// contains the agent token, so it must never go anywhere a reply tells us to.
bool isDebuggerOnPort(const QUrl &url, quint16 port)
{
    return url.isValid() && url.scheme() == "ws"_L1 && url.port() == port
        && (url.host() == "127.0.0.1"_L1 || url.host() == "localhost"_L1);
}

/// Avatars are only ever loaded from Discord's own servers over HTTPS;
/// anything else (other hosts, file:, data:, ...) is dropped.
QUrl trustedAvatarUrl(const QString &text)
{
    QUrl url(text, QUrl::StrictMode);
    if (url.isValid() && url.scheme() == "https"_L1 && isDiscordHost(url.host()))
        return url;
    return {};
}

/// Text from the page for our log: one line, printable, bounded.
QString sanitized(QString text)
{
    text.truncate(maxLogLength);
    for (QChar &c : text) {
        if (!c.isPrint())
            c = u' ';
    }
    return text;
}

} // namespace

InjectedDiscordSource::InjectedDiscordSource(Options options, QObject *parent)
    : DiscordSource(parent)
    , m_sourceOptions(options)
    , m_installations(DiscordInstallation::detect())
    , m_devTools(&m_network)
{
    qRegisterMetaType<afterimage::EncodedFrame>();

    m_timer.setInterval(2s);
    connect(&m_timer, &QTimer::timeout, this, &InjectedDiscordSource::tick);

    connect(&m_devTools, &DevToolsClient::attached, this, &InjectedDiscordSource::onDevToolsAttached);
    connect(&m_devTools, &DevToolsClient::detached, this, &InjectedDiscordSource::onDevToolsDetached);
    connect(&m_devTools, &DevToolsClient::eventReceived, this, &InjectedDiscordSource::onDevToolsEvent);

    connect(&m_agentServer, &AgentServer::agentConnected, this, &InjectedDiscordSource::onAgentConnected);
    connect(&m_agentServer, &AgentServer::agentDisconnected, this, &InjectedDiscordSource::onAgentDisconnected);
    connect(&m_agentServer, &AgentServer::messageReceived, this, &InjectedDiscordSource::onAgentMessage);
    connect(&m_agentServer, &AgentServer::frameReceived, &m_decoder, &FrameDecodePipeline::submit);
    connect(&m_decoder, &FrameDecodePipeline::frameDecoded, this, &DiscordSource::videoFrame);
}

InjectedDiscordSource::~InjectedDiscordSource()
{
    // Explicitly this class's stop(): virtual dispatch is over in a destructor.
    InjectedDiscordSource::stop();
}

QString InjectedDiscordSource::name() const
{
    return u"discord"_s;
}

void InjectedDiscordSource::start()
{
    if (m_running)
        return;
    if (!m_agentServer.listen()) {
        setStatus(Status::Error, tr("Could not open a local port for the connection to Discord."));
        return;
    }
    m_running = true;
    setStatus(Status::WaitingForDiscord, tr("Looking for Discord"));
    m_timer.start();
    tick();
}

void InjectedDiscordSource::stop()
{
    if (!m_running)
        return;
    m_running = false;
    m_timer.stop();
    // Closing the agent's socket makes the agent undo everything it did in
    // Discord; closing the DevTools session removes the reload hook.
    m_agentServer.close();
    m_devTools.detach();
    clearCall();
    setStatus(Status::Stopped);
}

void InjectedDiscordSource::captureOptionsChanged()
{
    sendConfiguration();
}

// ------------------------------------------------------------- discovery

void InjectedDiscordSource::tick()
{
    if (!m_running || m_agentServer.hasAgent() || m_probing)
        return;

    if (m_devTools.isAttached()) {
        // Attached but no agent: the page was probably navigating when the
        // script ran. Try again after a while.
        if (m_sinceInjection.isValid() && m_sinceInjection.durationElapsed() > reinjectAfter)
            inject();
        return;
    }

    m_portsToProbe.clear();
    if (m_sourceOptions.debugPort) {
        m_portsToProbe.append(*m_sourceOptions.debugPort);
    } else {
        for (const auto &installation : m_installations) {
            if (const auto port = installation->announcedDebugPort(); port && !m_portsToProbe.contains(*port))
                m_portsToProbe.append(*port);
        }
    }
    m_probing = true;
    probeNextPort();
}

void InjectedDiscordSource::probeNextPort()
{
    if (m_portsToProbe.isEmpty()) {
        m_probing = false;
        reportUnreachable();
        return;
    }
    const quint16 port = m_portsToProbe.takeFirst();
    m_devTools.listTargets(port, [this, port](bool ok, const QString &browser, const QList<DevToolsTarget> &targets) {
        onTargetsListed(port, ok, browser, targets);
    });
}

void InjectedDiscordSource::onTargetsListed(quint16 port, bool ok, const QString &browser,
                                            const QList<DevToolsTarget> &targets)
{
    if (!m_running) {
        m_probing = false;
        return;
    }
    // The port may be stale and reused by another program; only ever talk to
    // something that identifies itself as Discord.
    if (ok && browser.contains("discord"_L1, Qt::CaseInsensitive)) {
        const auto page = std::find_if(targets.cbegin(), targets.cend(), [port](const DevToolsTarget &target) {
            return isDiscordMainPage(target) && isDebuggerOnPort(target.webSocketDebuggerUrl, port);
        });
        if (page != targets.cend()) {
            m_probing = false;
            qCInfo(lcInjected) << "found Discord on DevTools port" << port;
            setStatus(Status::Connecting, tr("Connecting to Discord"));
            m_devTools.attach(page->webSocketDebuggerUrl);
            return;
        }
    }
    probeNextPort();
}

void InjectedDiscordSource::reportUnreachable()
{
    if (m_sourceOptions.debugPort) {
        setStatus(Status::WaitingForDiscord,
                  tr("Waiting for Discord on DevTools port %1").arg(*m_sourceOptions.debugPort));
        return;
    }
    if (m_installations.empty()) {
        setStatus(Status::Error, tr("No Discord installation was found."));
        return;
    }
    const bool anyConfigured = std::any_of(m_installations.cbegin(), m_installations.cend(),
                                           [](const auto &i) { return i->isDebugPortConfigured(); });
    if (!anyConfigured) {
        setStatus(Status::Error,
                  tr("Discord is not set up for the overlay yet. Open the overlay's settings (tray icon) and use "
                     "\"Set up Discord\" on the Discord page, then restart Discord."));
        return;
    }
    setStatus(Status::WaitingForDiscord,
              tr("Waiting for Discord (if it is already running, restart it once so the setup takes effect)"));
}

// -------------------------------------------------------------- DevTools

void InjectedDiscordSource::onDevToolsAttached()
{
    if (!m_running) {
        m_devTools.detach();
        return;
    }
    // Console events let the agent's messages reach our log even when its
    // own connection to us could not be established.
    m_attachedAtMs = QDateTime::currentMSecsSinceEpoch();
    m_devTools.send(u"Runtime.enable"_s);
    m_devTools.send(u"Page.enable"_s);
    // Re-runs the agent whenever Discord reloads its page (updates, Ctrl+R).
    // The registration lives and dies with this DevTools session.
    m_devTools.send(u"Page.addScriptToEvaluateOnNewDocument"_s, {{"source"_L1, agentScript()}});
    inject();
}

void InjectedDiscordSource::onDevToolsDetached()
{
    if (!m_running)
        return;
    qCInfo(lcInjected) << "lost the DevTools connection to Discord";
    m_sinceInjection.invalidate();
    m_agentServer.disconnectAgent();
    clearCall();
    setStatus(Status::WaitingForDiscord, tr("Waiting for Discord"));
}

void InjectedDiscordSource::onDevToolsEvent(const QString &method, const QJsonObject &params)
{
    if (method != "Runtime.consoleAPICalled"_L1 || m_agentServer.hasAgent())
        return;
    // Enabling the Runtime domain replays the page's console history, which
    // includes the messages of agents from earlier overlay runs.
    if (params.value("timestamp"_L1).toDouble() < double(m_attachedAtMs))
        return;
    const QJsonArray arguments = params.value("args"_L1).toArray();
    if (arguments.isEmpty() || arguments.first().toObject().value("value"_L1).toString() != "[droxid-afterimage]"_L1)
        return;
    QStringList parts;
    for (qsizetype i = 1; i < arguments.size(); ++i)
        parts << arguments.at(i).toObject().value("value"_L1).toVariant().toString();
    qCInfo(lcInjected).noquote() << "agent console:" << sanitized(parts.join(u' '));
}

void InjectedDiscordSource::inject()
{
    m_sinceInjection.start();
    const QJsonObject params{{"expression"_L1, agentScript()}, {"returnByValue"_L1, true}};
    m_devTools.send(u"Runtime.evaluate"_s, params, [this](bool ok, const QJsonObject &result) {
        if (!ok || result.contains("exceptionDetails"_L1)) {
            const QString detail = QString::fromUtf8(QJsonDocument(result).toJson(QJsonDocument::Compact));
            qCWarning(lcInjected).noquote() << "injecting the agent failed:" << detail;
            setStatus(Status::Error, tr("The overlay could not attach to this Discord version."));
            return;
        }
        qCInfo(lcInjected).noquote() << "agent:" << result.value("result"_L1).toObject().value("value"_L1).toString();
    });
}

QString InjectedDiscordSource::agentScript() const
{
    QFile file(u":/droxid-afterimage/agent.js"_s);
    if (!file.open(QIODevice::ReadOnly))
        qFatal("The agent script is missing from the program's resources.");
    QString script = QString::fromUtf8(file.readAll());

    const QJsonObject config{{"port"_L1, m_agentServer.port()}, {"token"_L1, m_agentServer.token()}};
    script.replace("/*__AFTERIMAGE_CONFIG__*/{}"_L1, QString::fromUtf8(QJsonDocument(config).toJson(QJsonDocument::Compact)));
    return script;
}

// ----------------------------------------------------------------- agent

void InjectedDiscordSource::onAgentConnected()
{
    qCInfo(lcInjected) << "agent connected";
}

void InjectedDiscordSource::onAgentDisconnected()
{
    if (!m_running)
        return;
    qCInfo(lcInjected) << "agent disconnected";
    clearCall();
    if (m_devTools.isAttached()) {
        // Typically a page reload; the reload hook starts a new agent, and
        // tick() injects one if that does not happen.
        m_sinceInjection.start();
        setStatus(Status::Connecting, tr("Reconnecting to Discord"));
    }
}

void InjectedDiscordSource::onAgentMessage(const QJsonObject &message)
{
    const QString type = message.value("t"_L1).toString();

    if (type == "hello"_L1) {
        if (message.value("protocol"_L1).toInt() != protocolVersion) {
            setStatus(Status::Error, tr("The agent inside Discord speaks a different protocol version."));
            m_agentServer.disconnectAgent();
            return;
        }
        sendConfiguration();
    } else if (type == "phase"_L1) {
        const QString phase = message.value("phase"_L1).toString();
        if (phase == "ready"_L1)
            setStatus(Status::Ready, tr("Connected to Discord"));
        else if (phase == "logged-out"_L1)
            setStatus(Status::Connecting, tr("Discord is not logged in"));
        else
            setStatus(Status::Connecting, tr("Discord is starting"));
    } else if (type == "state"_L1) {
        publishCall(message.value("call"_L1).toObject());
    } else if (type == "log"_L1) {
        const QString level = message.value("level"_L1).toString();
        const QString text = sanitized(message.value("msg"_L1).toString());
        if (level == "error"_L1 || level == "warn"_L1)
            qCWarning(lcInjected).noquote() << "agent:" << text;
        else
            qCInfo(lcInjected).noquote() << "agent:" << text;
    } else if (type == "stats"_L1) {
        qCInfo(lcInjected).noquote() << "agent stats:"
                                     << sanitized(QString::fromUtf8(
                                            QJsonDocument(message.value("streams"_L1).toObject())
                                                .toJson(QJsonDocument::Compact)));
    }
}

void InjectedDiscordSource::sendConfiguration()
{
    if (!m_agentServer.hasAgent())
        return;
    const CaptureOptions &capture = captureOptions();
    const QJsonObject options{
        {"maxWidth"_L1, capture.maxWidth},
        {"maxHeight"_L1, capture.maxHeight},
        {"fps"_L1, capture.framesPerSecond},
        {"quality"_L1, capture.quality},
        {"includeSelf"_L1, capture.includeSelf},
        {"includeScreens"_L1, capture.includeScreens},
        {"keepVideoWhileHidden"_L1, capture.keepVideoWhileHidden},
        {"verbose"_L1, m_sourceOptions.verbose},
        {"selfTest"_L1, m_sourceOptions.selfTest},
    };
    m_agentServer.sendToAgent({{"t"_L1, "configure"_L1}, {"options"_L1, options}});
}

void InjectedDiscordSource::publishCall(const QJsonObject &call)
{
    CallState state;
    state.inCall = call.value("inCall"_L1).toBool();
    state.channelId = call.value("channelId"_L1).toString().left(maxKeyLength);
    state.channelName = call.value("channelName"_L1).toString().left(maxNameLength);

    QList<QString> streamKeys;
    const QJsonArray participants = call.value("participants"_L1).toArray();
    for (const QJsonValue &value : participants) {
        if (state.participants.size() >= maxParticipants)
            break;
        const QJsonObject object = value.toObject();
        Participant participant;
        participant.id = object.value("id"_L1).toString().left(maxKeyLength);
        participant.displayName = object.value("name"_L1).toString().left(maxNameLength);
        participant.avatarUrl = trustedAvatarUrl(object.value("avatar"_L1).toString());
        participant.isSelf = object.value("self"_L1).toBool();
        participant.speaking = object.value("speaking"_L1).toBool();
        participant.muted = object.value("muted"_L1).toBool();
        participant.deafened = object.value("deafened"_L1).toBool();

        const QJsonArray streams = object.value("streams"_L1).toArray();
        for (const QJsonValue &streamValue : streams) {
            const QJsonObject streamObject = streamValue.toObject();
            VideoStream stream;
            stream.key = streamObject.value("key"_L1).toString();
            stream.kind = streamObject.value("kind"_L1).toString() == "screen"_L1 ? StreamKind::Screen
                                                                                   : StreamKind::Camera;
            if (stream.key.isEmpty() || stream.key.size() > maxKeyLength
                || participant.streams.size() >= maxStreamsPerParticipant)
                continue;
            streamKeys.append(stream.key);
            participant.streams.append(stream);
        }
        if (!participant.id.isEmpty())
            state.participants.append(participant);
    }

    m_inCall = state.inCall;
    m_decoder.setLiveStreams(streamKeys);
    Q_EMIT callStateChanged(state);
}

void InjectedDiscordSource::clearCall()
{
    if (!m_inCall)
        return;
    m_inCall = false;
    m_decoder.setLiveStreams({});
    Q_EMIT callStateChanged(CallState{});
}

} // namespace afterimage
