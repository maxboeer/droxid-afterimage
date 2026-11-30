#include "overlay/OverlayWindow.h"

#include <QGuiApplication>
#include <QLoggingCategory>
#include <QQmlError>
#include <QQuickItem>
#include <QScreen>

Q_LOGGING_CATEGORY(lcOverlay, "dov.overlay")

namespace dov {

OverlayWindow::OverlayWindow(QQmlEngine *engine)
    : QQuickView(engine, nullptr)
{
    setColor(Qt::transparent);
    // The scene decides how big the window is, never the other way round.
    setResizeMode(QQuickView::SizeViewToRootObject);
    setFlags(Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus | Qt::WindowTransparentForInput);
    setTitle(QStringLiteral("Discord Overlay"));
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
    connect(qGuiApp, &QGuiApplication::screenAdded, this, &OverlayWindow::updateMapping);
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, &OverlayWindow::updateMapping);

    qCInfo(lcOverlay) << "overlay window backend:" << backendName();
    updateMapping();
}

void OverlayWindow::setPlacement(const OverlayPlacement &placement)
{
    if (m_placement == placement)
        return;
    m_placement = placement;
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
    if (m_initialized)
        applyInteractive(interactive);
    Q_EMIT interactiveChanged(interactive);
}

void OverlayWindow::applyInteractive(bool interactive)
{
    // Set the opposite first: the Wayland platform plugin only sends an input
    // region when the flag actually changes, and this is also called for a
    // freshly created native window that has not been sent one yet.
    setFlag(Qt::WindowTransparentForInput, interactive);
    setFlag(Qt::WindowTransparentForInput, !interactive);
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

    applyPlacement(m_placement, sceneSize);
    if (!isVisible()) {
        show();
        // hide() destroys the native window and show() creates a new one,
        // which starts out accepting input everywhere. Without this the
        // overlay would swallow all clicks after its first hide/show cycle.
        applyInteractive(m_interactive);
    }
}

} // namespace dov
