// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QString>

#include <memory>

class QQmlEngine;

namespace afterimage {

class OverlayWindow;

/// Chooses and creates the OverlayWindow subclass that fits the running
/// session. This is the only place that knows which backends exist.
class OverlayWindowFactory
{
public:
    enum class Backend {
        Auto,
        LayerShell, ///< Wayland compositors with wlr-layer-shell.
        X11, ///< X11 sessions, or XWayland where layer-shell is missing.
        Window, ///< Ordinary window, for development.
    };

    /// Parses "auto", "layer-shell", "x11", "window". Unknown names yield Auto.
    static Backend backendFromName(const QString &name);

    /// Decides which backend to use and prepares the process for it. Must be
    /// called BEFORE the QGuiApplication is constructed, because the choice
    /// determines which Qt platform plugin has to be loaded.
    static void prepareEnvironment(Backend requested);

    /// The backend chosen by prepareEnvironment().
    static Backend chosenBackend();

    /// Creates the window for the chosen backend. Call after the
    /// QGuiApplication exists.
    static std::unique_ptr<OverlayWindow> create(QQmlEngine *engine);
};

} // namespace afterimage
