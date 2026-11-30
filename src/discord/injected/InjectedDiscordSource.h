#pragma once

#include "discord/DiscordSource.h"
#include "discord/injected/AgentServer.h"
#include "discord/injected/DevToolsClient.h"
#include "discord/injected/DiscordInstallation.h"
#include "video/FrameDecodePipeline.h"

#include <QElapsedTimer>
#include <QNetworkAccessManager>
#include <QTimer>

#include <optional>

namespace dov {

/// Gets call data and video out of the running Discord desktop client.
///
/// Discord offers no API for other participants' video, so this source asks
/// the client itself: it attaches to the client's DevTools port, evaluates
/// agent.js in the main window, and the agent then streams call snapshots and
/// video frames back over a local WebSocket (see AgentServer for the protocol).
///
/// The source keeps trying for as long as it runs, so the overlay and Discord
/// can be started, stopped and reloaded in any order.
class InjectedDiscordSource : public DiscordSource
{
    Q_OBJECT
public:
    struct Options {
        /// Use this DevTools port instead of looking for an installation.
        std::optional<quint16> debugPort;
        /// Show a generated test participant instead of the real call.
        bool selfTest = false;
        /// Forward the agent's statistics and detail messages to the log.
        bool verbose = false;
        /// Keep Discord receiving video while its window is hidden.
        bool keepVideoWhileHidden = true;
    };

    explicit InjectedDiscordSource(Options options, QObject *parent = nullptr);
    ~InjectedDiscordSource() override;

    QString name() const override;
    void start() override;
    void stop() override;

protected:
    void captureOptionsChanged() override;

private:
    void tick();
    void probeNextPort();
    void onTargetsListed(quint16 port, bool ok, const QString &browser, const QList<DevToolsTarget> &targets);
    void reportUnreachable();

    void onDevToolsAttached();
    void onDevToolsDetached();
    void onDevToolsEvent(const QString &method, const QJsonObject &params);
    void inject();

    void onAgentConnected();
    void onAgentDisconnected();
    void onAgentMessage(const QJsonObject &message);
    void sendConfiguration();
    void publishCall(const QJsonObject &call);
    void clearCall();

    QString agentScript() const;

    Options m_sourceOptions;
    std::vector<std::unique_ptr<DiscordInstallation>> m_installations;

    QNetworkAccessManager m_network;
    DevToolsClient m_devTools;
    AgentServer m_agentServer;
    FrameDecodePipeline m_decoder;

    QTimer m_timer;
    QElapsedTimer m_sinceInjection;
    qint64 m_attachedAtMs = 0;
    QList<quint16> m_portsToProbe;
    bool m_running = false;
    bool m_probing = false;
    bool m_inCall = false;
};

} // namespace dov
