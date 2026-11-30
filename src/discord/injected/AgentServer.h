#pragma once

#include "video/EncodedFrame.h"

#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QWebSocket>
#include <QWebSocketServer>

namespace dov {

/// The overlay's end of the connection to the agent script running inside
/// Discord (agent.js).
///
/// Protocol, version 1. The agent connects to
/// ws://127.0.0.1:<port>/agent?token=<token>; both values are handed to it at
/// injection time and the token is checked before anything is accepted, so
/// other local programs and web pages can not feed the overlay.
///
/// Text messages are JSON objects with a type field "t":
///   agent -> overlay
///     hello  { protocol, codec, href, releaseChannel }   first message
///     phase  { phase: "loading" | "logged-out" | "ready" }
///     state  { call: { inCall, channelId, channelName, participants: [
///                { id, name, avatar, self, speaking, muted, deafened,
///                  streams: [{ key, kind: "camera" | "screen" }] } ] } }
///     log    { level, msg }
///     stats  { streams: { <key>: { received, sent, errors, width, height } } }
///   overlay -> agent
///     configure { options: { maxWidth, maxHeight, fps, quality, includeSelf,
///                 includeScreens, keepVideoWhileHidden, verbose, selfTest } }
///
/// Binary messages are video frames, little endian:
///   "DOVF", u8 version (1), u8 codec (FrameCodec), u16 key length,
///   f64 capture time in ms, stream key (UTF-8), encoded picture.
///
/// The agent stops and cleans up after itself when the connection closes.
class AgentServer : public QObject
{
    Q_OBJECT
public:
    explicit AgentServer(QObject *parent = nullptr);
    ~AgentServer() override;

    /// Starts listening on a free loopback port. Returns false on failure.
    bool listen();
    void close();

    quint16 port() const { return m_server.serverPort(); }
    QString token() const { return m_token; }

    bool hasAgent() const { return !m_agent.isNull(); }
    void sendToAgent(const QJsonObject &message);
    void disconnectAgent();

Q_SIGNALS:
    void agentConnected();
    void agentDisconnected();
    void messageReceived(const QJsonObject &message);
    void frameReceived(const dov::EncodedFrame &frame);

private:
    void onNewConnection();
    void onBinaryMessage(const QByteArray &message);

    QWebSocketServer m_server;
    QPointer<QWebSocket> m_agent;
    QString m_token;
};

} // namespace dov
