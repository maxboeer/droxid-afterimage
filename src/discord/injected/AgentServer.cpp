#include "discord/injected/AgentServer.h"

#include <QJsonDocument>
#include <QLoggingCategory>
#include <QRandomGenerator>
#include <QUrlQuery>
#include <QtEndian>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcAgent, "dov.agent")

namespace dov {

namespace {

constexpr int frameHeaderSize = 16;

QString randomToken()
{
    quint32 words[8];
    QRandomGenerator::system()->fillRange(words);
    return QString::fromLatin1(QByteArray::fromRawData(reinterpret_cast<const char *>(words), sizeof(words)).toHex());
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
    , m_server(u"discord-overlay"_s, QWebSocketServer::NonSecureMode)
    , m_token(randomToken())
{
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
        const bool authorised = url.path() == "/agent"_L1 && QUrlQuery(url).queryItemValue(u"token"_s) == m_token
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
    if (message.size() < frameHeaderSize || !message.startsWith("DOVF"))
        return;
    const auto *data = reinterpret_cast<const uchar *>(message.constData());
    const quint8 version = data[4];
    const quint8 codec = data[5];
    const quint16 keyLength = qFromLittleEndian<quint16>(data + 6);
    if (version != 1 || message.size() < frameHeaderSize + keyLength)
        return;
    if (codec != quint8(FrameCodec::Jpeg) && codec != quint8(FrameCodec::WebP))
        return;

    EncodedFrame frame;
    frame.codec = FrameCodec(codec);
    frame.timestampMs = qFromLittleEndian<double>(data + 8);
    frame.streamKey = QString::fromUtf8(message.constData() + frameHeaderSize, keyLength);
    frame.payload = message.mid(frameHeaderSize + keyLength);
    Q_EMIT frameReceived(frame);
}

} // namespace dov
