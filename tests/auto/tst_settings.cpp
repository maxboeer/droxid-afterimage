// SPDX-License-Identifier: GPL-3.0-or-later
#include "settings/Settings.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace afterimage;

namespace {

QString read(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
}

} // namespace

class SettingsTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void startsWithDefaultsAndWritesNoFile()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(u"overlay.conf"_s);
        {
            Settings settings(path);
            QCOMPARE(settings.layout()->tileWidth(), 240);
            QCOMPARE(settings.layout()->corner(), LayoutSettings::Corner::TopRight);
            QCOMPARE(settings.appearance()->speakingColor(), QColor(0x23, 0xa5, 0x5a));
            QVERIFY(!settings.layout()->isModified());
        }
        // Merely running the program must not create a config file.
        QVERIFY(!QFile::exists(path));
    }

    void persistsChangesAcrossInstances()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(u"overlay.conf"_s);
        {
            Settings settings(path);
            settings.layout()->setCorner(LayoutSettings::Corner::BottomLeft);
            settings.layout()->setTileWidth(320);
            settings.layout()->setScreenName(u"DP-2"_s);
            settings.appearance()->setSpeakingColor(QColor(u"#ff8800"_s));
            settings.appearance()->setSpeakingBorderWidth(6);
            settings.appearance()->setOpacity(0.5);
            settings.participants()->setShowSelf(false);
            settings.video()->setFramesPerSecond(30);
            settings.shortcuts()->setEditLayout(u"Ctrl+F9"_s);
        } // the destructor flushes pending changes

        const QString text = read(path);
        // Enums and colours are stored in a form a person can read.
        QVERIFY2(text.contains("corner=BottomLeft"_L1), qPrintable(text));
        QVERIFY2(text.contains("speakingColor=#ffff8800"_L1), qPrintable(text));

        Settings reloaded(path);
        QCOMPARE(reloaded.layout()->corner(), LayoutSettings::Corner::BottomLeft);
        QCOMPARE(reloaded.layout()->tileWidth(), 320);
        QCOMPARE(reloaded.layout()->screenName(), u"DP-2"_s);
        QCOMPARE(reloaded.appearance()->speakingColor(), QColor(u"#ff8800"_s));
        QCOMPARE(reloaded.appearance()->speakingBorderWidth(), 6);
        QCOMPARE(reloaded.appearance()->opacity(), 0.5);
        QCOMPARE(reloaded.participants()->showSelf(), false);
        QCOMPARE(reloaded.video()->framesPerSecond(), 30);
        QCOMPARE(reloaded.shortcuts()->editLayout(), u"Ctrl+F9"_s);
        // Untouched settings keep their defaults.
        QCOMPARE(reloaded.layout()->columns(), 1);
    }

    void savesShortlyAfterAChangeWithoutBeingAsked()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(u"overlay.conf"_s);
        Settings settings(path);
        settings.layout()->setColumns(3);
        QVERIFY(!QFile::exists(path)); // debounced
        QTRY_VERIFY_WITH_TIMEOUT(read(path).contains("columns=3"_L1), 3000);
    }

    void clampsValuesFromCodeAndFromTheFile()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(u"overlay.conf"_s);
        {
            QFile file(path);
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write("[layout]\ntileWidth=99999\ncolumns=-4\ncorner=Nowhere\n"
                       "[appearance]\nopacity=7\nspeakingColor=not-a-colour\n"
                       "[video]\nframesPerSecond=abc\n");
        }
        Settings settings(path);
        QCOMPARE(settings.layout()->tileWidth(), LayoutSettings::maxTileWidth);
        QCOMPARE(settings.layout()->columns(), 1);
        QCOMPARE(settings.layout()->corner(), LayoutSettings::Corner::TopRight);
        QCOMPARE(settings.appearance()->opacity(), 1.0);
        QCOMPARE(settings.appearance()->speakingColor(), QColor(0x23, 0xa5, 0x5a));
        QCOMPARE(settings.video()->framesPerSecond(), 20);

        settings.layout()->setTileWidth(1);
        QCOMPARE(settings.layout()->tileWidth(), LayoutSettings::minTileWidth);
    }

    void notifiesOnlyOnRealChanges()
    {
        QTemporaryDir dir;
        Settings settings(dir.filePath(u"overlay.conf"_s));
        QSignalSpy group(settings.layout(), &SettingsGroup::changed);
        QSignalSpy any(&settings, &Settings::changed);

        settings.layout()->setTileWidth(settings.layout()->tileWidth());
        QCOMPARE(group.count(), 0);
        settings.layout()->setTileWidth(300);
        QCOMPARE(group.count(), 1);
        QCOMPARE(any.count(), 1);
        settings.appearance()->setShowNames(false);
        QCOMPARE(group.count(), 1);
        QCOMPARE(any.count(), 2);
    }

    void resetsGroupsAndEverything()
    {
        QTemporaryDir dir;
        Settings settings(dir.filePath(u"overlay.conf"_s));
        settings.layout()->setTileWidth(400);
        settings.layout()->setColumns(4);
        settings.appearance()->setCornerRadius(0);
        QVERIFY(settings.layout()->isModified());
        QCOMPARE(settings.layout()->defaultValue(u"tileWidth"_s).toInt(), 240);

        settings.layout()->resetToDefaults();
        QCOMPARE(settings.layout()->tileWidth(), 240);
        QCOMPARE(settings.layout()->columns(), 1);
        QVERIFY(!settings.layout()->isModified());
        QCOMPARE(settings.appearance()->cornerRadius(), 0); // other groups untouched

        settings.resetAll();
        QCOMPARE(settings.appearance()->cornerRadius(), 10);
    }
};

QTEST_GUILESS_MAIN(SettingsTest)
#include "tst_settings.moc"
