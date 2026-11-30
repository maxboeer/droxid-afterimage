#include "discord/injected/DevToolsClient.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QLoggingCategory>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcDevTools, "dov.devtools")

namespace dov {

DevToolsClient::DevToolsClient(QNetworkAccessManager *network, QObject *parent)
    : QObject(parent)
    , m_network(network)
{
    connect(&m_socket, &QWebSocket::connected, this, &DevToolsClient::attached);
    connect(&m_socket, &QWebSocket::disconnected, this, [this] {
        m_pending.clear();
        Q_EMIT detached();
    });
    connect(&m_socket, &QWebSocket::textMessageReceived, this, &DevToolsClient::onTextMessage);
    connect(&m_socket, &QWebSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
        qCDebug(lcDevTools) << "socket error:" << m_socket.errorString();
    });
}

DevToolsClient::~DevToolsClient() = default;

void DevToolsClient::listTargets(quint16 port, TargetsReply reply)
{
    const QString base = u"http://127.0.0.1:%1"_s.arg(port);

    // /json/version first: it tells us which application owns the port, so a
    // stale port file can never make us talk to some unrelated program.
    QNetworkRequest versionRequest{QUrl(base + "/json/version"_L1)};
    versionRequest.setTransferTimeout(2000);
    QNetworkReply *versionReply = m_network->get(versionRequest);
    connect(versionReply, &QNetworkReply::finished, this, [this, versionReply, base, reply] {
        versionReply->deleteLater();
        if (versionReply->error() != QNetworkReply::NoError) {
            reply(false, {}, {});
            return;
        }
        const QString browser
            = QJsonDocument::fromJson(versionReply->readAll()).object().value("User-Agent"_L1).toString();

        QNetworkRequest listRequest{QUrl(base + "/json/list"_L1)};
        listRequest.setTransferTimeout(2000);
        QNetworkReply *listReply = m_network->get(listRequest);
        connect(listReply, &QNetworkReply::finished, this, [listReply, browser, reply] {
            listReply->deleteLater();
            if (listReply->error() != QNetworkReply::NoError) {
                reply(false, browser, {});
                return;
            }
            QList<DevToolsTarget> targets;
            const QJsonArray array = QJsonDocument::fromJson(listReply->readAll()).array();
            for (const QJsonValue &value : array) {
                const QJsonObject object = value.toObject();
                targets.append({object.value("type"_L1).toString(), object.value("title"_L1).toString(),
                                QUrl(object.value("url"_L1).toString()),
                                QUrl(object.value("webSocketDebuggerUrl"_L1).toString())});
            }
            reply(true, browser, targets);
        });
    });
}

void DevToolsClient::attach(const QUrl &webSocketDebuggerUrl)
{
    m_socket.abort();
    m_pending.clear();
    m_socket.open(webSocketDebuggerUrl);
}

void DevToolsClient::detach()
{
    m_socket.close();
}

bool DevToolsClient::isAttached() const
{
    return m_socket.state() == QAbstractSocket::ConnectedState;
}

void DevToolsClient::send(const QString &method, const QJsonObject &params, Reply reply)
{
    if (!isAttached())
        return;
    const int id = ++m_nextId;
    if (reply)
        m_pending.insert(id, std::move(reply));
    const QJsonObject message{{"id"_L1, id}, {"method"_L1, method}, {"params"_L1, params}};
    m_socket.sendTextMessage(QString::fromUtf8(QJsonDocument(message).toJson(QJsonDocument::Compact)));
}

void DevToolsClient::onTextMessage(const QString &message)
{
    const QJsonObject object = QJsonDocument::fromJson(message.toUtf8()).object();

    if (object.contains("id"_L1)) {
        const Reply reply = m_pending.take(object.value("id"_L1).toInt());
        if (!reply)
            return;
        if (object.contains("error"_L1))
            reply(false, object.value("error"_L1).toObject());
        else
            reply(true, object.value("result"_L1).toObject());
        return;
    }
    if (object.contains("method"_L1))
        Q_EMIT eventReceived(object.value("method"_L1).toString(), object.value("params"_L1).toObject());
}

} // namespace dov
