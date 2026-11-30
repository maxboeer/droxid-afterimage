// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QUrl>
#include <QWebSocket>

#include <functional>

class QNetworkAccessManager;

namespace afterimage {

/// A debuggable target (page, iframe, worker, ...) of a Chromium DevTools
/// endpoint.
struct DevToolsTarget {
    QString type; ///< "page", "iframe", "worker", ...
    QString title;
    QUrl url;
    QUrl webSocketDebuggerUrl;
};

/// Minimal Chrome DevTools Protocol client: lists the targets of an endpoint
/// and talks JSON-RPC to one of them. It knows nothing about Discord.
class DevToolsClient : public QObject
{
    Q_OBJECT
public:
    /// result is the "result" object on success; on failure ok is false and
    /// result holds the protocol's "error" object.
    using Reply = std::function<void(bool ok, const QJsonObject &result)>;
    /// ok is false if the endpoint did not answer properly; browser is empty
    /// then, unless only the target list failed.
    using TargetsReply = std::function<void(bool ok, const QString &browser, const QList<DevToolsTarget> &targets)>;

    explicit DevToolsClient(QNetworkAccessManager *network, QObject *parent = nullptr);
    ~DevToolsClient() override;

    /// Asks the endpoint on 127.0.0.1:@p port which targets it has. @p browser
    /// is the endpoint's user agent, which identifies the application.
    void listTargets(quint16 port, TargetsReply reply);

    void attach(const QUrl &webSocketDebuggerUrl);
    void detach();
    bool isAttached() const;

    /// Sends a command; @p reply (optional) is called when the answer arrives.
    /// Pending replies are dropped, not called, when the connection closes.
    void send(const QString &method, const QJsonObject &params = {}, Reply reply = {});

Q_SIGNALS:
    void attached();
    void detached();
    void eventReceived(const QString &method, const QJsonObject &params);

private:
    void onTextMessage(const QString &message);

    QNetworkAccessManager *m_network;
    QWebSocket m_socket;
    QHash<int, Reply> m_pending;
    int m_nextId = 0;
};

} // namespace afterimage
