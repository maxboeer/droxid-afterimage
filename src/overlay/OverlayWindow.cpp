// SPDX-License-Identifier: GPL-3.0-or-later
#include "overlay/OverlayWindow.h"

#include <QGuiApplication>
#include <QLoggingCategory>
#include <QQmlError>
#include <QQuickItem>
#include <QScreen>

Q_LOGGING_CATEGORY(lcOverlay, "afterimage.overlay")

namespace afterimage {

OverlayWindow::OverlayWindow(QQmlEngine *engine)
    : QQuickView(engine, nullptr)
{
    setColor(Qt::transparent);
    // The scene decides how big the window is, never the other way round.
    setResizeMode(QQuickView::SizeViewToRootObject);
    setFlags(Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus | Qt::WindowTransparentForInput);
    setTitle(QStringLiteral("Droxid Afterimage"));
}

OverlayWindow::~OverlayWindow() = default;

void OverlayWindow::initialize(const QUrl &sceneUrl)
{
    Q_ASSERT(!m_initialized);

    setSource(sceneUrl);
    if (status() != QQuickView::Ready) {
        const auto sceneErrors = errors();
        for (const QQmlError &error : sceneErrors)
            qCCritical(lcOverlay).noquote() << error.toString();
        qFatal("The overlay scene could not be loaded.");
    }

    if (QScreen *screen = targetScreen())
        setScreen(screen);
    platformSetup();
    applyInteractive(m_interactive);
    m_initialized = true;

    connect(rootObject(), &QQuickItem::widthChanged, this, &OverlayWindow::sceneSizeChanged);
    connect(rootObject(), &QQuickItem::heightChanged, this, &OverlayWindow::sceneSizeChanged);
    // Screens come, go and change resolution while the overlay runs.
    const auto screensChanged = [this] {
        Q_EMIT screenSizeChanged();
        updateMapping();
    };
    const auto watch = [this, screensChanged](QScreen *screen) {
        connect(screen, &QScreen::geometryChanged, this, screensChanged);
        screensChanged();
    };
    const auto screens = QGuiApplication::screens();
    for (QScreen *screen : screens)
        connect(screen, &QScreen::geometryChanged, this, screensChanged);
    connect(qGuiApp, &QGuiApplication::screenAdded, this, watch);
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, screensChanged);
    connect(qGuiApp, &QGuiApplication::primaryScreenChanged, this, screensChanged);

    qCInfo(lcOverlay) << "overlay window backend:" << backendName();
    updateMapping();
}

void OverlayWindow::setPlacement(const OverlayPlacement &placement)
{
    if (m_placement == placement)
        return;
    const bool screenChanged = m_placement.screenName != placement.screenName;
    m_placement = placement;
    if (screenChanged)
        Q_EMIT screenSizeChanged();
    if (m_initialized)
        updateMapping();
}

void OverlayWindow::setOverlayEnabled(bool enabled)
{
    if (m_enabled == enabled)
        return;
    m_enabled = enabled;
    if (m_initialized)
        updateMapping();
}

void OverlayWindow::setInteractive(bool interactive)
{
    if (m_interactive == interactive)
        return;
    m_interactive = interactive;
    if (m_initialized) {
        applyInteractive(interactive);
        updateMapping(); // the effective placement depends on the mode
    }
    Q_EMIT interactiveChanged(interactive);
}

void OverlayWindow::applyInteractive(bool interactive)
{
    // Set the opposite first: the Wayland platform plugin only sends an input
    // region when the flag actually changes, and this is also called for a
    // freshly created native window that has not been sent one yet.
    setFlag(Qt::WindowTransparentForInput, interactive);
    setFlag(Qt::WindowTransparentForInput, !interactive);
    setFlag(Qt::WindowDoesNotAcceptFocus, !interactive);
    // On Wayland the new input region is double-buffered state that only takes
    // effect with the next wl_surface.commit. A static scene never renders
    // again by itself, so without this the old region would stay in force.
    update();
}

QScreen *OverlayWindow::targetScreen() const
{
    if (!m_placement.screenName.isEmpty()) {
        const auto screens = QGuiApplication::screens();
        for (QScreen *screen : screens) {
            if (screen->name() == m_placement.screenName)
                return screen;
        }
    }
    return QGuiApplication::primaryScreen();
}

QSize OverlayWindow::screenSize() const
{
    const QScreen *screen = targetScreen();
    return screen ? screen->size() : QSize();
}

void OverlayWindow::sceneSizeChanged()
{
    updateMapping();
}

void OverlayWindow::updateMapping()
{
    const QQuickItem *root = rootObject();
    const QSize sceneSize = root ? QSizeF(root->width(), root->height()).toSize() : QSize();
    const bool shouldShow = m_enabled && !sceneSize.isEmpty();

    if (!shouldShow) {
        if (isVisible())
            hide();
        return;
    }

    // A window can only move to another screen while it is unmapped on some
    // windowing systems (layer-shell surfaces are bound to an output for life).
    QScreen *wanted = targetScreen();
    if (wanted && screen() != wanted) {
        if (isVisible())
            hide();
        setScreen(wanted);
    }

    OverlayPlacement effective = m_placement;
    if (m_interactive) {
        effective.corner = Qt::TopLeftCorner;
        effective.margin = QPoint(0, 0);
    }
    applyPlacement(effective, sceneSize);
    if (!isVisible()) {
        show();
        // hide() destroys the native window and show() creates a new one,
        // which starts out accepting input everywhere. Without this the
        // overlay would swallow all clicks after its first hide/show cycle.
        applyInteractive(m_interactive);
    }
}

} // namespace afterimage
