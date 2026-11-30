// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QPoint>
#include <QQuickView>
#include <QString>

namespace afterimage {

/// Where the overlay sits on its screen: a corner plus the distance from it.
struct OverlayPlacement {
    Qt::Corner corner = Qt::TopRightCorner;
    QPoint margin{24, 24}; ///< Horizontal / vertical distance from the corner.
    QString screenName; ///< QScreen::name(); empty means the primary screen.

    bool operator==(const OverlayPlacement &) const = default;
};

/// A transparent, always-on-top window that normally lets all input pass
/// through to whatever is underneath it.
///
/// This base class owns everything that is the same on every desktop: it hosts
/// the QML scene, keeps the window exactly as large as the scene's root item
/// (so no more of the screen is covered than the tiles need), hides itself
/// while there is nothing to show, and tracks placement and interactivity.
///
/// How a window becomes "always on top, even over fullscreen applications" and
/// how it is positioned differs per windowing system, so that part is left to
/// subclasses: one per technique (wlr-layer-shell, X11 override-redirect, ...),
/// not one per desktop, because several desktops share a technique.
class OverlayWindow : public QQuickView
{
    Q_OBJECT
public:
    ~OverlayWindow() override;

    /// Human readable backend name for logs ("layer-shell", "x11", ...).
    virtual QString backendName() const = 0;

    /// Loads the scene and applies the platform setup. Call once. Placement,
    /// interactivity and the enabled flag set before this call are applied by
    /// it. The scene's root item must size itself (width/height) to its
    /// content; a 0x0 root means "nothing to show".
    void initialize(const QUrl &sceneUrl);

    /// Moves the overlay. Naming another screen emits screenSizeChanged().
    void setPlacement(const OverlayPlacement &placement);
    const OverlayPlacement &placement() const { return m_placement; }

    /// Master switch. The window is only mapped while enabled AND the scene
    /// has a non-empty size.
    void setOverlayEnabled(bool enabled);
    bool isOverlayEnabled() const { return m_enabled; }

    /// Interactive windows accept pointer and keyboard input (used for
    /// rearranging the overlay); non-interactive ones are click-through.
    /// An interactive window ignores the placement and is put at the screen's
    /// top-left corner instead: the scene is expected to make itself as large
    /// as the screen (screenSize()) then, so things can be dragged anywhere.
    /// Default: false.
    void setInteractive(bool interactive);
    bool isInteractive() const { return m_interactive; }

    /// Logical size of the screen the overlay is (or will be) shown on.
    QSize screenSize() const;

Q_SIGNALS:
    void interactiveChanged(bool interactive);
    /// The target screen or its size changed.
    void screenSizeChanged();

protected:
    explicit OverlayWindow(QQmlEngine *engine);

    /// One-time setup of the native window, called before it is first shown.
    virtual void platformSetup() = 0;

    /// Positions a window of @p size according to @p placement. Called before
    /// the window is shown and whenever the size, placement or screen changes.
    virtual void applyPlacement(const OverlayPlacement &placement, const QSize &size) = 0;

    /// Switches between click-through and input-accepting. The default toggles
    /// Qt::WindowTransparentForInput, which both the Wayland and the X11
    /// platform plugins translate into an empty input region, and whether the
    /// window may take keyboard focus.
    virtual void applyInteractive(bool interactive);

    /// The screen named by the placement, falling back to the primary screen.
    QScreen *targetScreen() const;

private:
    void sceneSizeChanged();
    void updateMapping();

    OverlayPlacement m_placement;
    bool m_initialized = false;
    bool m_enabled = false;
    bool m_interactive = false;
};

} // namespace afterimage
