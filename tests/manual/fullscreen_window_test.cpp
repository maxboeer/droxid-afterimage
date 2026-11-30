// SPDX-License-Identifier: GPL-3.0-or-later
// Companion to overlay_window_test: a plain fullscreen window painted solid
// magenta, to check that an overlay is stacked above fullscreen applications.
// Run with QT_QPA_PLATFORM=wayland or xcb. Stop with SIGTERM.
#include <QGuiApplication>
#include <QPainter>
#include <QRasterWindow>

#include <csignal>

namespace {
class Fullscreen : public QRasterWindow
{
protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter(this).fillRect(QRect(QPoint(), size()), QColor(255, 0, 255));
    }
};
} // namespace

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    std::signal(SIGTERM, [](int) { QGuiApplication::quit(); });
    Fullscreen window;
    window.showFullScreen();
    return app.exec();
}
