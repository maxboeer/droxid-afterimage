// SPDX-License-Identifier: GPL-3.0-or-later
#include "discord/injected/AgentServer.h"

#include <QJsonDocument>
#include <QSignalSpy>
#include <QTest>
#include <QWebSocket>
#include <QtEndian>

using namespace Qt::StringLiterals;
using namespace afterimage;

namespace {

const QString discordOrigin = u"https://discord.com"_s;

QUrl agentUrl(const AgentServer &server, const QString &token)
{
    return QUrl(u"ws://127.0.0.1:%1/agent?token=%2"_s.arg(server.port()).arg(token));
}

QByteArray frameMessage(const QByteArray &key, const QByteArray &payload, quint8 version = 1, quint8 codec = 1)
{
    QByteArray message("DAIF");
    message.append(char(version)).append(char(codec));
    message.resize(16);
    qToLittleEndian<quint16>(quint16(key.size()), message.data() + 6);
    qToLittleEndian<double>(1234.5, message.data() + 8);
    return message + key + payload;
}

} // namespace

class AgentServerTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void initTestCase() { qRegisterMetaType<afterimage::EncodedFrame>(); }

    void acceptsAnAgentWithTokenAndDiscordOrigin()
    {
        AgentServer server;
        QVERIFY(server.listen());
        QSignalSpy connected(&server, &AgentServer::agentConnected);
        QSignalSpy messages(&server, &AgentServer::messageReceived);
        QSignalSpy frames(&server, &AgentServer::frameReceived);

        QWebSocket agent(discordOrigin);
        agent.open(agentUrl(server, server.token()));
        QVERIFY(connected.wait());
        QVERIFY(server.hasAgent());
        // The server sees the agent before the client socket has finished its
        // own side of the handshake; sending earlier would be dropped.
        QTRY_COMPARE(agent.state(), QAbstractSocket::ConnectedState);

        agent.sendTextMessage(u"{\"t\":\"hello\",\"protocol\":1}"_s);
        QVERIFY(messages.wait());
        QCOMPARE(messages.first().first().toJsonObject().value("t"_L1).toString(), u"hello"_s);

        agent.sendBinaryMessage(frameMessage("c:streäm", "JPEGDATA"));
        QVERIFY(frames.wait());
        const auto frame = frames.first().first().value<EncodedFrame>();
        QCOMPARE(frame.streamKey, u"c:streäm"_s);
        QCOMPARE(frame.payload, QByteArray("JPEGDATA"));
        QCOMPARE(frame.codec, FrameCodec::Jpeg);
        QCOMPARE(frame.timestampMs, 1234.5);

        // The overlay's messages reach the agent.
        QSignalSpy received(&agent, &QWebSocket::textMessageReceived);
        server.sendToAgent({{"t"_L1, "configure"_L1}});
        QVERIFY(received.wait());
        QVERIFY(received.first().first().toString().contains("configure"_L1));
    }

    void rejectsWrongTokenAndForeignOrigin_data()
    {
        QTest::addColumn<QString>("origin");
        QTest::addColumn<bool>("correctToken");
        QTest::newRow("wrong token") << discordOrigin << false;
        QTest::newRow("foreign origin") << u"https://example.com"_s << true;
        QTest::newRow("lookalike origin") << u"https://notdiscord.com"_s << true;
        QTest::newRow("no origin") << QString() << true;
    }

    void rejectsWrongTokenAndForeignOrigin()
    {
        QFETCH(QString, origin);
        QFETCH(bool, correctToken);

        AgentServer server;
        QVERIFY(server.listen());
        QSignalSpy connected(&server, &AgentServer::agentConnected);

        QWebSocket client(origin);
        QSignalSpy closed(&client, &QWebSocket::disconnected);
        client.open(agentUrl(server, correctToken ? server.token() : u"0000"_s));
        QVERIFY(closed.wait());
        QCOMPARE(connected.count(), 0);
        QVERIFY(!server.hasAgent());
    }

    void ignoresMalformedFrames()
    {
        AgentServer server;
        QVERIFY(server.listen());
        QSignalSpy connected(&server, &AgentServer::agentConnected);
        QSignalSpy frames(&server, &AgentServer::frameReceived);

        QWebSocket agent(discordOrigin);
        agent.open(agentUrl(server, server.token()));
        QVERIFY(connected.wait());
        QTRY_COMPARE(agent.state(), QAbstractSocket::ConnectedState);

        agent.sendBinaryMessage("short");
        agent.sendBinaryMessage(QByteArray("XXXX") + frameMessage("k", "p").mid(4)); // wrong magic
        agent.sendBinaryMessage(frameMessage("k", "p", 2)); // unknown version
        agent.sendBinaryMessage(frameMessage("k", "p", 1, 99)); // unknown codec
        agent.sendBinaryMessage(frameMessage("", "p")); // no stream key
        agent.sendBinaryMessage(frameMessage(QByteArray(300, 'k'), "p")); // key far too long
        QByteArray truncated = frameMessage("a-long-stream-key", "");
        truncated.chop(5); // key length points past the end
        agent.sendBinaryMessage(truncated);
        agent.sendBinaryMessage(frameMessage("good", "x"));

        QVERIFY(frames.wait());
        QCOMPARE(frames.count(), 1);
        QCOMPARE(frames.first().first().value<EncodedFrame>().streamKey, u"good"_s);
    }

    void aNewAgentReplacesTheOldOne()
    {
        AgentServer server;
        QVERIFY(server.listen());
        QSignalSpy connected(&server, &AgentServer::agentConnected);

        QWebSocket first(discordOrigin);
        QSignalSpy firstClosed(&first, &QWebSocket::disconnected);
        first.open(agentUrl(server, server.token()));
        QVERIFY(connected.wait());

        QWebSocket second(discordOrigin);
        second.open(agentUrl(server, server.token()));
        QVERIFY(connected.wait());
        QVERIFY(firstClosed.count() == 1 || firstClosed.wait());
        QVERIFY(server.hasAgent());
    }
};

QTEST_GUILESS_MAIN(AgentServerTest)
#include "tst_agentserver.moc"
