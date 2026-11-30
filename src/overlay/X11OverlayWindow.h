// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "overlay/OverlayWindow.h"

namespace afterimage {

/// Overlay for X11 sessions, and for Wayland compositors without
/// wlr-layer-shell (GNOME) by running as an XWayland client.
///
/// Uses an override-redirect window, which the window manager does not manage
/// and therefore never stacks below anything. Transparency needs a compositing
/// manager, which every current desktop provides.
class X11OverlayWindow : public OverlayWindow
{
    Q_OBJECT
public:
    explicit X11OverlayWindow(QQmlEngine *engine);

    QString backendName() const override;

protected:
    void platformSetup() override;
    void applyPlacement(const OverlayPlacement &placement, const QSize &size) override;
};

} // namespace afterimage
