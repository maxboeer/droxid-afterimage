// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/TileModel.h"

#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace afterimage;

namespace {

Participant person(const QString &id, bool camera = false, bool screen = false)
{
    Participant p;
    p.id = id;
    p.displayName = "Name "_L1 + id;
    if (camera)
        p.streams.append({"c:"_L1 + id, StreamKind::Camera});
    if (screen)
        p.streams.append({"s:"_L1 + id, StreamKind::Screen});
    return p;
}

CallState call(const QList<Participant> &participants)
{
    CallState state;
    state.inCall = true;
    state.channelId = u"1"_s;
    state.participants = participants;
    return state;
}

QStringList tileIds(const TileModel &model)
{
    QStringList ids;
    for (int row = 0; row < model.rowCount(); ++row)
        ids << model.index(row).data(TileModel::TileIdRole).toString();
    return ids;
}

} // namespace

class TileModelTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void derivesTilesFromParticipants()
    {
        TileModel model;
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);

        model.setCallState(call({person(u"a"_s), person(u"b"_s, true), person(u"c"_s, true, true)}));
        QCOMPARE(tileIds(model), (QStringList{u"user:a"_s, u"user:b"_s, u"user:c"_s, u"screen:s:c"_s}));

        QCOMPARE(model.index(0).data(TileModel::HasVideoRole).toBool(), false);
        QCOMPARE(model.index(1).data(TileModel::StreamKeyRole).toString(), u"c:b"_s);
        QCOMPARE(model.index(1).data(TileModel::HasVideoRole).toBool(), true);
        QCOMPARE(model.index(3).data(TileModel::IsScreenRole).toBool(), true);
        QCOMPARE(model.index(3).data(TileModel::ParticipantIdRole).toString(), u"c"_s);
        QCOMPARE(model.streamKeys().size(), 3);
    }

    void updatesInPlaceWithoutReset()
    {
        TileModel model;
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        model.setCallState(call({person(u"a"_s), person(u"b"_s)}));

        QSignalSpy resets(&model, &QAbstractItemModel::modelReset);
        QSignalSpy inserts(&model, &QAbstractItemModel::rowsInserted);
        QSignalSpy removes(&model, &QAbstractItemModel::rowsRemoved);
        QSignalSpy changes(&model, &QAbstractItemModel::dataChanged);
        const QPersistentModelIndex b(model.index(1));

        // A speaking flag and a camera turning on are changes to existing rows.
        Participant a = person(u"a"_s);
        a.speaking = true;
        model.setCallState(call({a, person(u"b"_s, true)}));
        QCOMPARE(resets.count(), 0);
        QCOMPARE(inserts.count(), 0);
        QCOMPARE(removes.count(), 0);
        QVERIFY(changes.count() >= 1);
        QVERIFY(b.isValid());
        QCOMPARE(b.data(TileModel::StreamKeyRole).toString(), u"c:b"_s);
        QCOMPARE(model.index(0).data(TileModel::SpeakingRole).toBool(), true);

        // Someone joining in front must not disturb the existing rows' identity.
        model.setCallState(call({person(u"0"_s), a, person(u"b"_s, true)}));
        QCOMPARE(resets.count(), 0);
        QCOMPARE(inserts.count(), 1);
        QVERIFY(b.isValid());
        QCOMPARE(b.row(), 2);
        QCOMPARE(b.data(TileModel::TileIdRole).toString(), u"user:b"_s);

        // An identical snapshot changes nothing at all.
        const int changesBefore = int(changes.count());
        model.setCallState(call({person(u"0"_s), a, person(u"b"_s, true)}));
        QCOMPARE(int(changes.count()), changesBefore);
        QCOMPARE(inserts.count(), 1);
    }

    void handlesRemovalReorderAndLeavingTheCall()
    {
        TileModel model;
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        QSignalSpy resets(&model, &QAbstractItemModel::modelReset);
        QSignalSpy counts(&model, &TileModel::countChanged);

        model.setCallState(call({person(u"a"_s, true, true), person(u"b"_s), person(u"c"_s, true)}));
        QCOMPARE(model.count(), 4);

        model.setCallState(call({person(u"c"_s, true), person(u"a"_s, true)}));
        QCOMPARE(tileIds(model), (QStringList{u"user:c"_s, u"user:a"_s}));

        model.setCallState(call({person(u"b"_s), person(u"a"_s, true, true), person(u"c"_s, true)}));
        QCOMPARE(tileIds(model), (QStringList{u"user:b"_s, u"user:a"_s, u"screen:s:a"_s, u"user:c"_s}));

        model.setCallState(CallState{});
        QCOMPARE(model.count(), 0);
        QCOMPARE(resets.count(), 0);
        QVERIFY(counts.count() >= 4);
    }

    void canHideParticipantsWithoutVideo()
    {
        TileModel model;
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        model.setCallState(call({person(u"a"_s), person(u"b"_s, true), person(u"c"_s, false, true)}));
        QCOMPARE(model.count(), 4);

        model.setShowParticipantsWithoutVideo(false);
        // c has no camera, so no person tile, but the screen share stays.
        QCOMPARE(tileIds(model), (QStringList{u"user:b"_s, u"screen:s:c"_s}));

        model.setShowParticipantsWithoutVideo(true);
        QCOMPARE(model.count(), 4);
    }
};

QTEST_GUILESS_MAIN(TileModelTest)
#include "tst_tilemodel.moc"
