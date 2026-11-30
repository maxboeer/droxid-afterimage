// SPDX-License-Identifier: GPL-3.0-or-later
#include "discord/injected/DiscordInstallation.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace afterimage;

namespace {

/// An installation whose files live in a temporary directory.
class FakeInstallation : public DiscordInstallation
{
public:
    explicit FakeInstallation(QString root)
        : m_root(std::move(root))
    {
    }
    QString description() const override { return u"fake"_s; }
    bool isPresent() const override { return true; }
    QString userDataDir() const override { return m_root + "/profile"_L1; }
    QString flagsFilePath() const override { return m_root + "/config/flags.conf"_L1; }
    QString launchCommand() const override { return u"fake"_s; }

private:
    QString m_root;
};

QString read(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
}

void write(const QString &path, const QByteArray &content)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(content);
}

} // namespace

class DiscordInstallationTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void configuresAndUnconfiguresTheFlagsFile()
    {
        QTemporaryDir dir;
        const FakeInstallation installation(dir.path());
        QVERIFY(!installation.isDebugPortConfigured());

        QString error;
        QVERIFY2(installation.configureDebugPort(&error), qPrintable(error));
        QVERIFY(installation.isDebugPortConfigured());
        QVERIFY(read(installation.flagsFilePath()).contains("--remote-debugging-port=0\n"_L1));

        // A second run must not add the flag again.
        QVERIFY(installation.configureDebugPort(&error));
        QCOMPARE(read(installation.flagsFilePath()).count("--remote-debugging-port"_L1), 1);

        QVERIFY(installation.unconfigureDebugPort(&error));
        QVERIFY(!installation.isDebugPortConfigured());
        QVERIFY(!read(installation.flagsFilePath()).contains("droxid-afterimage"_L1));
    }

    void keepsTheUsersOwnFlags()
    {
        QTemporaryDir dir;
        const FakeInstallation installation(dir.path());
        write(installation.flagsFilePath(), "# mine\n--enable-features=Foo\n\n--ozone-platform-hint=auto");

        QString error;
        QVERIFY(installation.configureDebugPort(&error));
        QVERIFY(installation.unconfigureDebugPort(&error));
        QCOMPARE(read(installation.flagsFilePath()), u"# mine\n--enable-features=Foo\n\n--ozone-platform-hint=auto\n"_s);
    }

    void respectsAPortTheUserConfiguredThemselves()
    {
        QTemporaryDir dir;
        const FakeInstallation installation(dir.path());
        write(installation.flagsFilePath(), "--remote-debugging-port=9222\n");

        QString error;
        QVERIFY(installation.isDebugPortConfigured());
        QVERIFY(installation.configureDebugPort(&error));
        QCOMPARE(read(installation.flagsFilePath()), u"--remote-debugging-port=9222\n"_s);

        // Removing our setup must not remove a port that was never ours.
        QVERIFY(installation.unconfigureDebugPort(&error));
        QCOMPARE(read(installation.flagsFilePath()), u"--remote-debugging-port=9222\n"_s);
        QVERIFY(installation.isDebugPortConfigured());
    }

    void ignoresThingsThatAreNotRegularFiles()
    {
        QTemporaryDir dir;
        const FakeInstallation installation(dir.path());
        // A directory where the port file should be (a FIFO would block).
        QVERIFY(QDir().mkpath(installation.userDataDir() + "/DevToolsActivePort"_L1));
        QVERIFY(!installation.announcedDebugPort());
    }

    void readsTheAnnouncedPort_data()
    {
        QTest::addColumn<QByteArray>("content");
        QTest::addColumn<int>("expected"); // -1: none
        QTest::newRow("chromium format") << QByteArray("46751\n/devtools/browser/abc\n") << 46751;
        QTest::newRow("port only") << QByteArray("9222") << 9222;
        QTest::newRow("garbage") << QByteArray("hello\n") << -1;
        QTest::newRow("zero") << QByteArray("0\n") << -1;
        QTest::newRow("out of range") << QByteArray("70000\n") << -1;
        QTest::newRow("empty") << QByteArray() << -1;
    }

    void readsTheAnnouncedPort()
    {
        QFETCH(QByteArray, content);
        QFETCH(int, expected);

        QTemporaryDir dir;
        const FakeInstallation installation(dir.path());
        QVERIFY(!installation.announcedDebugPort());

        write(installation.userDataDir() + "/DevToolsActivePort"_L1, content);
        const auto port = installation.announcedDebugPort();
        QCOMPARE(port ? int(*port) : -1, expected);
    }
};

QTEST_GUILESS_MAIN(DiscordInstallationTest)
#include "tst_discordinstallation.moc"
