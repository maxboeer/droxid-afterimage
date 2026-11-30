// SPDX-License-Identifier: GPL-3.0-or-later
#include "overlay/OverlayWindowFactory.h"

#include "overlay/PlainOverlayWindow.h"
#include "overlay/WaylandGlobals.h"
#include "overlay/X11OverlayWindow.h"
#ifdef AFTERIMAGE_HAVE_LAYERSHELL
#include "overlay/LayerShellOverlayWindow.h"
#endif

#include <QLoggingCategory>
#include <QQuickWindow>

Q_DECLARE_LOGGING_CATEGORY(lcOverlay)

namespace afterimage {

namespace {

OverlayWindowFactory::Backend s_chosen = OverlayWindowFactory::Backend::Window;

bool layerShellUsable()
{
#ifdef AFTERIMAGE_HAVE_LAYERSHELL
    return WaylandGlobals::isAdvertised("zwlr_layer_shell_v1");
#else
    return false;
#endif
}

OverlayWindowFactory::Backend detect()
{
    using Backend = OverlayWindowFactory::Backend;

    const QByteArray forcedPlatform = qgetenv("QT_QPA_PLATFORM");
    const bool waylandSession = !qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY");
    const bool x11Available = !qEnvironmentVariableIsEmpty("DISPLAY");

    if (waylandSession && !forcedPlatform.startsWith("xcb") && layerShellUsable())
        return Backend::LayerShell;
    // Covers real X11 sessions and Wayland compositors without layer-shell
    // (GNOME), where an XWayland window is the only way to stay on top.
    if (x11Available)
        return Backend::X11;
    return Backend::Window;
}

} // namespace

OverlayWindowFactory::Backend OverlayWindowFactory::backendFromName(const QString &name)
{
    if (name == QLatin1String("layer-shell"))
        return Backend::LayerShell;
    if (name == QLatin1String("x11"))
        return Backend::X11;
    if (name == QLatin1String("window"))
        return Backend::Window;
    return Backend::Auto;
}

void OverlayWindowFactory::prepareEnvironment(Backend requested)
{
    s_chosen = requested == Backend::Auto ? detect() : requested;

    if (s_chosen == Backend::LayerShell && !layerShellUsable()) {
        // Without the protocol Qt would silently create an ordinary toplevel.
        qCWarning(lcOverlay) << "layer-shell requested but not available; using the x11 backend instead";
        s_chosen = qEnvironmentVariableIsEmpty("DISPLAY") ? Backend::Window : Backend::X11;
    }
    if (s_chosen == Backend::Window && requested == Backend::Auto
        && qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY") && qEnvironmentVariableIsEmpty("DISPLAY")) {
        // Qt aborts without a message when it finds no display server at all.
        qCCritical(lcOverlay) << "neither WAYLAND_DISPLAY nor DISPLAY is set: no display server to show the overlay on";
    }

    switch (s_chosen) {
    case Backend::LayerShell:
        qputenv("QT_QPA_PLATFORM", "wayland");
        break;
    case Backend::X11:
        qputenv("QT_QPA_PLATFORM", "xcb");
        break;
    case Backend::Auto:
    case Backend::Window:
        break;
    }

    // Per-pixel transparency has to be requested before the first
    // QQuickWindow is created.
    QQuickWindow::setDefaultAlphaBuffer(true);
}

OverlayWindowFactory::Backend OverlayWindowFactory::chosenBackend()
{
    return s_chosen;
}

std::unique_ptr<OverlayWindow> OverlayWindowFactory::create(QQmlEngine *engine)
{
    switch (s_chosen) {
    case Backend::LayerShell:
#ifdef AFTERIMAGE_HAVE_LAYERSHELL
        return std::make_unique<LayerShellOverlayWindow>(engine);
#else
        qCWarning(lcOverlay) << "built without LayerShellQt; falling back to an ordinary window";
        break;
#endif
    case Backend::X11:
        return std::make_unique<X11OverlayWindow>(engine);
    case Backend::Auto:
    case Backend::Window:
        break;
    }
    return std::make_unique<PlainOverlayWindow>(engine);
}

} // namespace afterimage
