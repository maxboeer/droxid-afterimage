// SPDX-License-Identifier: GPL-3.0-or-later
#include "overlay/X11OverlayWindow.h"

#include <QScreen>

namespace afterimage {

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
    // takes focus, and stacked above fullscreen windows (Wayland-native and
    // XWayland ones under KWin), which WindowStaysOnTopHint on a managed
    // window does not guarantee.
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

} // namespace afterimage
