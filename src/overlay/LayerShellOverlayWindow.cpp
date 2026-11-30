// SPDX-License-Identifier: GPL-3.0-or-later
#include "overlay/LayerShellOverlayWindow.h"

#include <LayerShellQt/Window>

namespace afterimage {

LayerShellOverlayWindow::LayerShellOverlayWindow(QQmlEngine *engine)
    : OverlayWindow(engine)
{
}

QString LayerShellOverlayWindow::backendName() const
{
    return QStringLiteral("layer-shell");
}

void LayerShellOverlayWindow::platformSetup()
{
    // Must happen before the first show(): it makes Qt create a layer surface
    // instead of an xdg-toplevel for this window.
    LayerShellQt::Window *layer = LayerShellQt::Window::get(this);
    layer->setLayer(LayerShellQt::Window::LayerOverlay);
    layer->setScope(QStringLiteral("droxid-afterimage"));
    layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
#ifdef AFTERIMAGE_LAYERSHELL_HAS_ACTIVATE_ON_SHOW
    layer->setActivateOnShow(false);
#endif
    // -1: neither reserve screen space nor be pushed around by panels.
    layer->setExclusiveZone(-1);
}

void LayerShellOverlayWindow::applyInteractive(bool interactive)
{
    // A layer surface only ever receives key presses if it asks for them.
    // "On demand" gives it the keyboard when the user clicks it, like a
    // normal window, without locking every other window out.
    LayerShellQt::Window::get(this)->setKeyboardInteractivity(
        interactive ? LayerShellQt::Window::KeyboardInteractivityOnDemand
                    : LayerShellQt::Window::KeyboardInteractivityNone);
    OverlayWindow::applyInteractive(interactive);
}

void LayerShellOverlayWindow::applyPlacement(const OverlayPlacement &placement, const QSize &size)
{
    using Layer = LayerShellQt::Window;

    const bool left = placement.corner == Qt::TopLeftCorner || placement.corner == Qt::BottomLeftCorner;
    const bool top = placement.corner == Qt::TopLeftCorner || placement.corner == Qt::TopRightCorner;

    Layer::Anchors anchors;
    anchors.setFlag(left ? Layer::AnchorLeft : Layer::AnchorRight);
    anchors.setFlag(top ? Layer::AnchorTop : Layer::AnchorBottom);

    // Only the margins of the anchored edges take effect.
    const QMargins margins(left ? placement.margin.x() : 0,
                           top ? placement.margin.y() : 0,
                           left ? 0 : placement.margin.x(),
                           top ? 0 : placement.margin.y());

    Layer *layer = Layer::get(this);
    // The output is bound when the surface is created (on show()), from this
    // property if set, else from QWindow::screen(). Set it explicitly so the
    // choice does not depend on what Qt believes about the window's screen.
#ifdef AFTERIMAGE_LAYERSHELL_HAS_SET_SCREEN
    layer->setScreen(targetScreen());
#else
    // LayerShellQt before 6.6 has no such setter and binds the surface to
    // QWindow::screen(), which OverlayWindow has already set to this screen.
    setScreen(targetScreen());
#endif
    layer->setAnchors(anchors);
    layer->setMargins(margins);
#ifdef AFTERIMAGE_LAYERSHELL_HAS_DESIRED_SIZE
    layer->setDesiredSize(size);
#else
    // LayerShellQt before 6.4 sizes the surface from the window geometry.
    resize(size);
#endif
}

} // namespace afterimage
