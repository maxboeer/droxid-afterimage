// SPDX-License-Identifier: GPL-3.0-or-later
// Manual test for the overlay window backends (src/overlay). Not part of the
// app. Shows a scene of opaque rectangles separated by fully transparent gaps
// plus one semi-transparent rectangle, and runs a scripted scenario.
//
//   overlay-window-test --backend auto|layer-shell|x11|window
//                       --corner tl|tr|bl|br --margin x,y
//                       --scenario static|resize|interactive|placement
//                       [--duration seconds] [--interval ms]
//
// Stop it with SIGTERM (click-through windows cannot be closed by clicking).

#include "app/UnixSignals.h"
#include "overlay/OverlayWindow.h"
#include "overlay/OverlayWindowFactory.h"

#include <QDir>
#include <QGuiApplication>
#include <QQmlContext>
#include <QLoggingCategory>
#include <QQmlEngine>
#include <QQuickItem>
#include <QScreen>
#include <QTemporaryFile>
#include <QTimer>

#include <cstdio>
#include <unistd.h>

using namespace Qt::StringLiterals;
using namespace afterimage;

namespace {

// Level 0..3 selects the scene size; level 0 is 0x0 ("nothing to show").
// Layout (level 3, 300x200): red | gap | green on top, blue (semi-transparent)
// bottom left, yellow bottom right, all separated by transparent gaps.
const char kScene[] = R"(
import QtQuick
Item {
    id: root
    property int level: 3
    readonly property real w: [0, 100, 200, 300][level]
    readonly property real h: [0, 70, 130, 200][level]
    width: w
    height: h
    component Box: Rectangle {
        id: box
        property alias hovered: ma.containsMouse
        signal clicked
        MouseArea {
            id: ma
            anchors.fill: parent
            hoverEnabled: true
            onEntered: logger.log("enter " + box.objectName)
            onExited: logger.log("exit " + box.objectName)
            onClicked: { logger.log("click " + box.objectName); box.clicked() }
        }
        border.color: hovered ? "white" : "transparent"
        border.width: 4
    }
    Box { objectName: "red";    x: 0;   y: 0;   width: 100; height: 60; color: "#ff0000" }
    Box { objectName: "green";  x: 200; y: 0;   width: 100; height: 60; color: "#00ff00" }
    Box { objectName: "blue";   x: 0;   y: 120; width: 100; height: 80; color: "#800000ff" }
    Box { objectName: "yellow"; x: 200; y: 120; width: 100; height: 80; color: "#ffff00" }
}
)";

class Logger : public QObject
{
    Q_OBJECT
public:
    Q_INVOKABLE void log(const QString &text) const { out() << "mouse: " << text << Qt::endl; }
    static QTextStream &out();
};

QTextStream &Logger::out()
{
    static QTextStream s(stdout);
    return s;
}

QTextStream &out() { return Logger::out(); }

Qt::Corner parseCorner(const QString &s)
{
    if (s == u"tl") return Qt::TopLeftCorner;
    if (s == u"bl") return Qt::BottomLeftCorner;
    if (s == u"br") return Qt::BottomRightCorner;
    return Qt::TopRightCorner;
}

} // namespace

int main(int argc, char **argv)
{
    QString backend = u"auto"_s, scenario = u"static"_s;
    OverlayPlacement placement;
    int duration = 0, interval = 0;
    for (int i = 1; i < argc; ++i) {
        const QString a = QString::fromLocal8Bit(argv[i]);
        const QString v = i + 1 < argc ? QString::fromLocal8Bit(argv[i + 1]) : QString();
        if (a == u"--backend") { backend = v; ++i; }
        else if (a == u"--scenario") { scenario = v; ++i; }
        else if (a == u"--corner") { placement.corner = parseCorner(v); ++i; }
        else if (a == u"--duration") { duration = v.toInt(); ++i; }
        else if (a == u"--interval") { interval = v.toInt(); ++i; } // ms between scenario steps
        else if (a == u"--margin") {
            const auto parts = v.split(u',');
            if (parts.size() == 2)
                placement.margin = QPoint(parts[0].toInt(), parts[1].toInt());
            ++i;
        }
    }

    OverlayWindowFactory::prepareEnvironment(OverlayWindowFactory::backendFromName(backend));
    QGuiApplication app(argc, argv);
    afterimage::UnixSignals signals;
    QObject::connect(&signals, &afterimage::UnixSignals::terminationRequested, &app, [] {
        std::puts("exiting");
        std::fflush(stdout);
        QCoreApplication::quit();
    });

    QQmlEngine engine;
    Logger logger;
    engine.rootContext()->setContextProperty(u"logger"_s, &logger);
    auto window = OverlayWindowFactory::create(&engine);

    QTemporaryFile file(QDir::tempPath() + u"/overlay-test-XXXXXX.qml"_s);
    if (!file.open())
        qFatal("cannot create temp file");
    file.write(kScene);
    file.flush();

    window->setPlacement(placement);
    window->initialize(QUrl::fromLocalFile(file.fileName()));
    out() << "backend: " << window->backendName() << " platform: " << app.platformName()
          << " scenario: " << scenario << " pid: " << getpid() << Qt::endl;

    auto geom = [&](const char *why) {
        out() << "geometry(" << why << "): visible=" << window->isVisible() << " "
              << window->x() << "," << window->y() << " " << window->width() << "x" << window->height()
              << " dpr=" << window->devicePixelRatio() << " screen=" << window->screen()->name()
              << " " << window->screen()->geometry().width() << "x" << window->screen()->geometry().height()
              << Qt::endl;
    };
    QObject::connect(window.get(), &QWindow::widthChanged, [&] { geom("width"); });
    QObject::connect(window.get(), &QWindow::heightChanged, [&] { geom("height"); });
    QObject::connect(window.get(), &QWindow::visibleChanged, [&] { geom("visible"); });
    QObject::connect(window.get(), &OverlayWindow::interactiveChanged, [&](bool on) {
        out() << "interactive=" << on << Qt::endl;
    });
    QQuickItem *root = window->rootObject();
    auto setLevel = [root](int level) {
        root->setProperty("level", level);
        out() << "scene level " << level << " (" << root->width() << "x" << root->height() << ")" << Qt::endl;
    };

    QTimer timer;
    int step = 0;
    if (scenario == u"resize") {
        // Starting at level 3: 2, 1, 0 (hidden), 1, 2, 3, 0 (hidden), 3, then repeating.
        static const int levels[] = {2, 1, 0, 1, 2, 3, 0, 3};
        timer.setInterval(interval ? interval : 1000);
        QObject::connect(&timer, &QTimer::timeout, [&] { setLevel(levels[step++ % 8]); });
        timer.start();
    } else if (scenario == u"interactive") {
        timer.setInterval(interval ? interval : 2000);
        QObject::connect(&timer, &QTimer::timeout, [&] { window->setInteractive(!window->isInteractive()); });
        timer.start();
    } else if (scenario == u"placement") {
        static const Qt::Corner corners[] = {Qt::TopLeftCorner, Qt::TopRightCorner, Qt::BottomRightCorner,
                                             Qt::BottomLeftCorner};
        timer.setInterval(interval ? interval : 2000);
        QObject::connect(&timer, &QTimer::timeout, [&] {
            OverlayPlacement p = window->placement();
            p.corner = corners[step++ % 4];
            out() << "corner " << int(p.corner) << Qt::endl;
            window->setPlacement(p);
        });
        timer.start();
    }
    if (duration > 0)
        QTimer::singleShot(duration * 1000, &app, &QGuiApplication::quit);

    window->setOverlayEnabled(true);
    const int rc = app.exec();
    out() << "exiting" << Qt::endl;
    return rc;
}

#include "overlay_window_test.moc"
