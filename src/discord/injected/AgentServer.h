// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "video/EncodedFrame.h"

#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QWebSocket>
#include <QWebSocketServer>

namespace afterimage {

/// The overlay's end of the connection to the agent script running inside
/// Discord (agent.js).
///
/// Protocol, version 1. The agent connects to
/// ws://127.0.0.1:<port>/agent?token=<token>; both values are handed to it at
/// injection time. The path, the token and the Origin (a Discord domain) are
/// checked before anything is accepted: the token keeps other local programs
/// out, the origin check keeps web pages out.
///
/// Text messages are JSON objects with a type field "t":
///   agent -> overlay
///     hello  { protocol, codec, href, releaseChannel }   first message; only
///            "protocol" is evaluated, the rest is informational
///     phase  { phase: "loading" | "logged-out" | "ready" }
///     state  { call: { inCall, channelId, channelName, participants: [
///                { id, name, avatar, self, speaking, muted, deafened,
///                  streams: [{ key, kind: "camera" | "screen" }] } ] } }
///            outside a call: { call: { inCall: false } }
///     log    { level, msg }
///     stats  { streams: { <key>: { received, sent, errors, width, height,
///            lastError } } }                 only while "verbose" is on
///   overlay -> agent
///     configure { options: { maxWidth, maxHeight, fps, quality, includeSelf,
///                 includeScreens, keepVideoWhileHidden, verbose, selfTest } }
///
/// Binary messages are video frames, little endian:
///   "DAIF", u8 version (1), u8 codec (FrameCodec), u16 key length,
///   f64 capture time in ms, stream key (UTF-8, at most 256 bytes), encoded
///   picture. Messages larger than 4 MiB are refused.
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
    /// Closes the agent's socket and emits agentDisconnected(), if there is
    /// an agent. A newly connecting agent replaces the current one this way.
    void disconnectAgent();

Q_SIGNALS:
    void agentConnected();
    void agentDisconnected();
    void messageReceived(const QJsonObject &message);
    void frameReceived(const afterimage::EncodedFrame &frame);

private:
    void onNewConnection();
    void onBinaryMessage(const QByteArray &message);

    QWebSocketServer m_server;
    QPointer<QWebSocket> m_agent;
    QString m_token;
};

} // namespace afterimage
