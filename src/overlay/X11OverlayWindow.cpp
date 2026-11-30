#include "overlay/X11OverlayWindow.h"

#include <QScreen>

namespace dov {

X11OverlayWindow::X11OverlayWindow(QQmlEngine *engine)
    : OverlayWindow(engine)
{
}

QString X11OverlayWindow::backendName() const
{
    return QStringLiteral("x11");
}

void X11OverlayWindow::platformSetup()
{
    // Bypass = override-redirect: not in the task bar or client list, never
    // takes focus. Verified on KWin 6.8 under XWayland: it is drawn above both
    // Wayland-native and XWayland fullscreen windows (a managed window with
    // WindowStaysOnTopHint alone is not guaranteed that).
    setFlags(flags() | Qt::X11BypassWindowManagerHint | Qt::WindowStaysOnTopHint | Qt::Tool);
}

void X11OverlayWindow::applyPlacement(const OverlayPlacement &placement, const QSize &size)
{
    const QScreen *target = targetScreen();
    if (!target)
        return;

    const QRect area = target->geometry();
    const bool left = placement.corner == Qt::TopLeftCorner || placement.corner == Qt::BottomLeftCorner;
    const bool top = placement.corner == Qt::TopLeftCorner || placement.corner == Qt::TopRightCorner;

    const int x = left ? area.left() + placement.margin.x()
                       : area.right() + 1 - placement.margin.x() - size.width();
    const int y = top ? area.top() + placement.margin.y()
                      : area.bottom() + 1 - placement.margin.y() - size.height();
    setPosition(x, y);
}

} // namespace dov
