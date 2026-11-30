// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "overlay/OverlayWindow.h"

namespace afterimage {

/// Overlay for Wayland compositors implementing wlr-layer-shell
/// (zwlr_layer_shell_v1): KDE Plasma (KWin), Sway, Hyprland, niri, COSMIC,
/// Wayfire, labwc, river.
///
/// The surface is placed on the protocol's "overlay" layer, which compositors
/// stack above everything else including fullscreen windows, and is anchored
/// to a screen corner so the compositor keeps it in place.
class LayerShellOverlayWindow : public OverlayWindow
{
    Q_OBJECT
public:
    explicit LayerShellOverlayWindow(QQmlEngine *engine);

    QString backendName() const override;

protected:
    void platformSetup() override;
    void applyPlacement(const OverlayPlacement &placement, const QSize &size) override;
    void applyInteractive(bool interactive) override;
};

} // namespace afterimage
