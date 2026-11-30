// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/RemoteControl.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace afterimage;

class RemoteControlTest : public QObject
{
    Q_OBJECT

    // A name of its own, so the test never talks to a real overlay.
    const QString m_instance = u"test%1"_s.arg(QCoreApplication::applicationPid());

private Q_SLOTS:
    void initTestCase()
    {
        if (!QDBusConnection::sessionBus().isConnected())
            QSKIP("no D-Bus session bus available");
    }

    void commandsReachTheRegisteredInstance()
    {
        // Nobody is listening yet.
        QVERIFY(!RemoteControl::send(u"ToggleEdit"_s, m_instance));

        RemoteControl instance(m_instance);
        QCOMPARE(instance.registerInstance(), RemoteControl::Registration::Registered);
        QSignalSpy edit(&instance, &RemoteControl::toggleEditRequested);
        QSignalSpy overlay(&instance, &RemoteControl::toggleOverlayRequested);
        QSignalSpy settings(&instance, &RemoteControl::settingsRequested);
        QSignalSpy quit(&instance, &RemoteControl::quitRequested);

        // A call to our own connection is delivered through the event loop.
        QVERIFY(RemoteControl::send(u"ToggleEdit"_s, m_instance));
        QVERIFY(RemoteControl::send(u"ToggleOverlay"_s, m_instance));
        QVERIFY(RemoteControl::send(u"ShowSettings"_s, m_instance));
        QVERIFY(RemoteControl::send(u"Quit"_s, m_instance));
        QCOMPARE(edit.count(), 1);
        QCOMPARE(overlay.count(), 1);
        QCOMPARE(settings.count(), 1);
        QCOMPARE(quit.count(), 1);

        QVERIFY(!RemoteControl::send(u"NoSuchCommand"_s, m_instance));
    }

    void onlyOneInstanceCanRegisterAName()
    {
        // A second process is simulated by a second private bus connection.
        RemoteControl first(m_instance + u"b"_s);
        QCOMPARE(first.registerInstance(), RemoteControl::Registration::Registered);

        QDBusConnection other = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"second"_s);
        QVERIFY(other.isConnected());
        QVERIFY(!other.registerService(RemoteControl::serviceName(m_instance + u"b"_s)));
        QDBusConnection::disconnectFromBus(u"second"_s);
    }
};

QTEST_GUILESS_MAIN(RemoteControlTest)
#include "tst_remotecontrol.moc"
