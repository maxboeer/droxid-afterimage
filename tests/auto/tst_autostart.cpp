#include "app/Autostart.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace dov;

class AutostartTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void createsAndRemovesTheEntry()
    {
        QTemporaryDir dir;
        // The autostart directory does not exist on a fresh account.
        const Autostart autostart(dir.filePath(u"autostart"_s), u"/opt/my apps/discord-overlay"_s);
        QVERIFY(!autostart.isEnabled());

        QVERIFY(autostart.setEnabled(true));
        QVERIFY(autostart.isEnabled());

        QFile file(autostart.entryPath());
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QString entry = QString::fromUtf8(file.readAll());
        QVERIFY(entry.startsWith("[Desktop Entry]\n"_L1));
        QVERIFY(entry.contains("Type=Application\n"_L1));
        // A path with a space has to stay one argument.
        QVERIFY2(entry.contains("Exec=\"/opt/my apps/discord-overlay\"\n"_L1), qPrintable(entry));

        QVERIFY(autostart.setEnabled(true)); // idempotent
        QVERIFY(autostart.setEnabled(false));
        QVERIFY(!autostart.isEnabled());
        QVERIFY(autostart.setEnabled(false)); // idempotent
    }
};

QTEST_GUILESS_MAIN(AutostartTest)
#include "tst_autostart.moc"
