// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/AppController.h"
#include "app/OverlayController.h"
#include "settings/Settings.h"
#include "video/FrameRouter.h"

#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace afterimage;

namespace {

const QSize screen(1920, 1080);
// Three 240x135 tiles in a column with 8 px gaps.
const QSize contentSize(240, 3 * 135 + 2 * 8);

CallState threePeople()
{
    CallState call;
    call.inCall = true;
    for (const QString &id : {u"a"_s, u"b"_s, u"c"_s}) {
        Participant p;
        p.id = id;
        p.displayName = id;
        call.participants.append(p);
    }
    return call;
}

/// The real overlay scene with the real singletons behind it, shown in a
/// plain (offscreen) window so that pointer input can be simulated.
struct Scene {
    QTemporaryDir dir;
    Settings settings{dir.filePath(u"overlay.conf"_s)};
    OverlayController overlay{nullptr};
    AppController app{nullptr};
    FrameRouter router;
    QQmlEngine engine;
    QQuickView view{&engine, nullptr};

    Scene()
    {
        overlay.tiles()->setCallState(threePeople());
        overlay.setEditArea(screen);
        view.setResizeMode(QQuickView::SizeViewToRootObject);
        view.loadFromModule("DroxidAfterimage", "Main");
    }

    QQuickItem *item(const QString &name) const { return view.rootObject()->findChild<QQuickItem *>(name); }

    QRectF contentRect() const
    {
        const QQuickItem *content = item(u"content"_s);
        return {content->x(), content->y(), content->width(), content->height()};
    }

    /// Presses at @p from, moves in steps (a drag is only recognised after
    /// some movement) and releases at from + delta.
    void drag(const QPoint &from, const QPoint &delta)
    {
        QTest::mousePress(&view, Qt::LeftButton, Qt::NoModifier, from);
        const int steps = 8;
        for (int i = 1; i <= steps; ++i)
            QTest::mouseMove(&view, from + delta * i / steps, 5);
        QTest::mouseRelease(&view, Qt::LeftButton, Qt::NoModifier, from + delta, 5);
    }
};

} // namespace

class EditModeTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void sceneIsAsLargeAsItsContentOutsideEditMode()
    {
        Scene scene;
        QCOMPARE(scene.view.status(), QQuickView::Ready);
        QCOMPARE(scene.view.rootObject()->size().toSize(), contentSize);
        QCOMPARE(scene.contentRect().topLeft(), QPointF(0, 0));
    }

    void editModeCoversTheScreenAndKeepsTheTilesWhereTheyWere()
    {
        Scene scene;
        scene.overlay.setEditMode(true);
        QCOMPARE(scene.view.rootObject()->size().toSize(), screen);
        // Default placement: top-right corner, 24 px from both edges.
        QCOMPARE(scene.contentRect(), QRectF(1920 - 24 - 240, 24, 240, contentSize.height()));

        // Leaving without touching anything changes nothing.
        scene.overlay.setEditMode(false);
        QCOMPARE(scene.view.rootObject()->size().toSize(), contentSize);
        QCOMPARE(scene.settings.layout()->corner(), LayoutSettings::Corner::TopRight);
        QCOMPARE(scene.settings.layout()->marginX(), 24);
        QCOMPARE(scene.settings.layout()->marginY(), 24);
    }

    void draggingMovesTheTilesAndStoresCornerAndDistance()
    {
        Scene scene;
        scene.view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&scene.view));
        scene.overlay.setEditMode(true);
        QTRY_COMPARE(scene.view.size(), screen);

        const QRectF before = scene.contentRect();
        scene.drag(before.center().toPoint(), QPoint(-1000, 600));

        const QRectF after = scene.contentRect();
        QCOMPARE(after.topLeft(), before.topLeft() + QPointF(-1000, 600));

        // Now nearest to the bottom-left corner; the distances follow.
        const LayoutSettings *layout = scene.settings.layout();
        QCOMPARE(layout->corner(), LayoutSettings::Corner::BottomLeft);
        QCOMPARE(layout->marginX(), int(after.left()));
        QCOMPARE(layout->marginY(), int(screen.height() - after.bottom()));

        scene.overlay.setEditMode(false);
        QCOMPARE(layout->corner(), LayoutSettings::Corner::BottomLeft);
        QCOMPARE(scene.view.rootObject()->size().toSize(), contentSize);
    }

    void tilesCanNotBeDraggedOffTheScreen()
    {
        Scene scene;
        scene.view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&scene.view));
        scene.overlay.setEditMode(true);
        QTRY_COMPARE(scene.view.size(), screen);

        scene.drag(scene.contentRect().center().toPoint(), QPoint(-1800, 900));
        const QRectF after = scene.contentRect();
        QCOMPARE(after.left(), 0.0);
        QCOMPARE(after.bottom(), double(screen.height()));
        QCOMPARE(scene.settings.layout()->marginX(), 0);
        QCOMPARE(scene.settings.layout()->marginY(), 0);
    }

    void draggingTheHandleResizesTheTilesAwayFromTheCorner()
    {
        Scene scene;
        scene.view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&scene.view));
        scene.overlay.setEditMode(true);
        QTRY_COMPARE(scene.view.size(), screen);

        const QQuickItem *handle = scene.item(u"resizeHandle"_s);
        QVERIFY(handle);
        // Anchored top-right, so the handle sits at the bottom-left.
        const QPointF handleCentre = handle->mapToScene(QPointF(handle->width() / 2, handle->height() / 2));
        QVERIFY(handleCentre.x() < scene.contentRect().left());
        QVERIFY(handleCentre.y() > scene.contentRect().bottom());

        scene.drag(handleCentre.toPoint(), QPoint(-100, 0));
        QCOMPARE(scene.settings.layout()->tileWidth(), 340);

        // The anchored corner did not move.
        const QRectF after = scene.contentRect();
        QCOMPARE(after.right(), 1920.0 - 24);
        QCOMPARE(after.top(), 24.0);
        QCOMPARE(after.width(), 340.0);
    }

    void doneButtonLeavesEditMode()
    {
        Scene scene;
        scene.view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&scene.view));
        scene.overlay.setEditMode(true);
        QTRY_COMPARE(scene.view.size(), screen);

        const QQuickItem *done = scene.item(u"doneButton"_s);
        QVERIFY(done);
        QTest::mouseClick(&scene.view, Qt::LeftButton, Qt::NoModifier,
                          done->mapToScene(QPointF(done->width() / 2, done->height() / 2)).toPoint());
        QTRY_VERIFY(!scene.overlay.editMode());
    }

    void escapeLeavesEditMode()
    {
        Scene scene;
        scene.view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&scene.view));
        scene.view.requestActivate();
        scene.overlay.setEditMode(true);
        QTRY_COMPARE(scene.view.size(), screen);

        QTest::keyClick(&scene.view, Qt::Key_Escape);
        QTRY_VERIFY(!scene.overlay.editMode());
    }

    void previewTilesAppearingLaterStayOnTheChosenCorner()
    {
        // Edit mode entered outside a call: the stand-in tiles arrive after
        // the scene has switched to edit mode.
        Scene scene;
        scene.overlay.tiles()->setCallState(CallState{});
        scene.settings.layout()->setCorner(LayoutSettings::Corner::BottomRight);
        scene.overlay.setEditMode(true);
        scene.overlay.tiles()->setCallState(threePeople());

        const QRectF rect = scene.contentRect();
        QCOMPARE(rect.right(), 1920.0 - 24);
        QCOMPARE(rect.bottom(), 1080.0 - 24);
    }
};

QTEST_MAIN(EditModeTest)
#include "tst_editmode.moc"
