// SPDX-License-Identifier: GPL-3.0-or-later
#include "discord/injected/AgentServer.h"

#include <QDataStream>
#include <QJsonDocument>
#include <QLoggingCategory>
#include <QRandomGenerator>
#include <QUrlQuery>

#include <array>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcAgent, "afterimage.agent")

namespace afterimage {

namespace {

constexpr qsizetype frameHeaderSize = 16;
constexpr quint32 frameMagic = 0x46494144; // "DAIF" read as a little-endian integer
constexpr qsizetype maxStreamKeyLength = 256;
// A tile-sized JPEG is a few dozen kilobytes; a call snapshot a few. Nothing
// legitimate comes near this, and it bounds what a peer can make us buffer.
constexpr quint64 maxMessageSize = quint64(4) * 1024 * 1024;

/// 256 random bits from the operating system, as hex.
QString randomToken()
{
    std::array<quint32, 8> words{};
    QRandomGenerator::system()->fillRange(words.data(), qsizetype(words.size()));
    QString token;
    for (const quint32 word : words)
        token += QString::number(word, 16).rightJustified(8, u'0');
    return token;
}

/// Comparison whose duration does not depend on where the strings differ.
bool equalInConstantTime(const QString &a, const QString &b)
{
    if (a.size() != b.size())
        return false;
    uint difference = 0;
    for (qsizetype i = 0; i < a.size(); ++i)
        difference |= uint(a.at(i).unicode() ^ b.at(i).unicode());
    return difference == 0;
}

bool isDiscordOrigin(const QString &origin)
{
    const QString host = QUrl(origin).host();
    return host == "discord.com"_L1 || host.endsWith(".discord.com"_L1) || host == "discordapp.com"_L1
        || host.endsWith(".discordapp.com"_L1);
}

} // namespace

AgentServer::AgentServer(QObject *parent)
    : QObject(parent)
    , m_server(u"droxid-afterimage"_s, QWebSocketServer::NonSecureMode)
    , m_token(randomToken())
{
    // One agent at a time; nobody else has a reason to queue up.
    m_server.setMaxPendingConnections(4);
    connect(&m_server, &QWebSocketServer::newConnection, this, &AgentServer::onNewConnection);
}

AgentServer::~AgentServer()
{
    close();
}

bool AgentServer::listen()
{
    if (m_server.isListening())
        return true;
    return m_server.listen(QHostAddress::LocalHost, 0);
}

void AgentServer::close()
{
    disconnectAgent();
    m_server.close();
}

void AgentServer::sendToAgent(const QJsonObject &message)
{
    if (m_agent)
        m_agent->sendTextMessage(QString::fromUtf8(QJsonDocument(message).toJson(QJsonDocument::Compact)));
}

void AgentServer::disconnectAgent()
{
    if (!m_agent)
        return;
    QWebSocket *agent = m_agent;
    m_agent.clear();
    agent->disconnect(this);
    agent->close();
    agent->deleteLater();
    Q_EMIT agentDisconnected();
}

void AgentServer::onNewConnection()
{
    while (QWebSocket *socket = m_server.nextPendingConnection()) {
        const QUrl url = socket->requestUrl();
        const bool authorised = url.path() == "/agent"_L1
            && equalInConstantTime(QUrlQuery(url).queryItemValue(u"token"_s), m_token)
            && isDiscordOrigin(socket->origin());
        if (!authorised) {
            qCWarning(lcAgent) << "rejected a connection from origin" << socket->origin();
            socket->close(QWebSocketProtocol::CloseCodePolicyViolated);
            socket->deleteLater();
            continue;
        }

        // A freshly injected agent replaces whatever was connected before.
        disconnectAgent();
        m_agent = socket;
        socket->setParent(this);
        socket->setMaxAllowedIncomingMessageSize(maxMessageSize);
        socket->setMaxAllowedIncomingFrameSize(maxMessageSize);

        connect(socket, &QWebSocket::textMessageReceived, this, [this](const QString &text) {
            const QJsonDocument document = QJsonDocument::fromJson(text.toUtf8());
            if (document.isObject())
                Q_EMIT messageReceived(document.object());
        });
        connect(socket, &QWebSocket::binaryMessageReceived, this, &AgentServer::onBinaryMessage);
        connect(socket, &QWebSocket::disconnected, this, [this, socket] {
            if (m_agent != socket)
                return;
            m_agent.clear();
            socket->deleteLater();
            Q_EMIT agentDisconnected();
        });
        Q_EMIT agentConnected();
    }
}

void AgentServer::onBinaryMessage(const QByteArray &message)
{
    QDataStream header(message);
    header.setByteOrder(QDataStream::LittleEndian);
    header.setFloatingPointPrecision(QDataStream::DoublePrecision);
    quint32 magic = 0;
    quint8 version = 0;
    quint8 codec = 0;
    quint16 keyLength = 0;
    double timestampMs = 0;
    header >> magic >> version >> codec >> keyLength >> timestampMs;

    if (header.status() != QDataStream::Ok || magic != frameMagic || version != 1)
        return;
    if (codec != quint8(FrameCodec::Jpeg) && codec != quint8(FrameCodec::WebP))
        return;
    if (keyLength == 0 || keyLength > maxStreamKeyLength || message.size() < frameHeaderSize + keyLength)
        return;

    const QByteArrayView body = QByteArrayView(message).sliced(frameHeaderSize);
    EncodedFrame frame;
    frame.codec = FrameCodec(codec);
    frame.timestampMs = timestampMs;
    frame.streamKey = QString::fromUtf8(body.first(keyLength));
    frame.payload = body.sliced(keyLength).toByteArray();
    Q_EMIT frameReceived(frame);
}

} // namespace afterimage
