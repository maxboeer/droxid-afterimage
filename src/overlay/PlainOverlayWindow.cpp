// SPDX-License-Identifier: GPL-3.0-or-later
#include "overlay/PlainOverlayWindow.h"

namespace afterimage {

PlainOverlayWindow::PlainOverlayWindow(QQmlEngine *engine)
    : OverlayWindow(engine)
{
}

QString PlainOverlayWindow::backendName() const
{
    return QStringLiteral("window");
}

void PlainOverlayWindow::platformSetup()
{
    setFlags(Qt::Window);
    // Transparent tiles are hard to judge on an arbitrary desktop background.
    setColor(QColor(40, 42, 48));
}

void PlainOverlayWindow::applyPlacement(const OverlayPlacement &, const QSize &)
{
    // The window manager places ordinary windows.
}

void PlainOverlayWindow::applyInteractive(bool)
{
    // Always interactive; an ordinary window has to be movable and closable.
}

} // namespace afterimage
