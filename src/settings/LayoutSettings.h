// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "settings/SettingsGroup.h"

#include <QPointF>
#include <QRectF>
#include <QSizeF>

#include <algorithm>
#include <cmath>

namespace afterimage {

/// Where the overlay sits and how its tiles are arranged.
class LayoutSettings : public SettingsGroup
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Settings.layout")
    Q_PROPERTY(QString screenName READ screenName WRITE setScreenName NOTIFY changed FINAL)
    Q_PROPERTY(Corner corner READ corner WRITE setCorner NOTIFY changed FINAL)
    Q_PROPERTY(int marginX READ marginX WRITE setMarginX NOTIFY changed FINAL)
    Q_PROPERTY(int marginY READ marginY WRITE setMarginY NOTIFY changed FINAL)
    Q_PROPERTY(int tileWidth READ tileWidth WRITE setTileWidth NOTIFY changed FINAL)
    Q_PROPERTY(int columns READ columns WRITE setColumns NOTIFY changed FINAL)
    Q_PROPERTY(int spacing READ spacing WRITE setSpacing NOTIFY changed FINAL)
    // Limits, for the user interface. Not settings: constant and not stored.
    Q_PROPERTY(int minTileWidth MEMBER minTileWidth CONSTANT STORED false FINAL)
    Q_PROPERTY(int maxTileWidth MEMBER maxTileWidth CONSTANT STORED false FINAL)
    Q_PROPERTY(int maxColumns MEMBER maxColumns CONSTANT STORED false FINAL)
    Q_PROPERTY(int maxSpacing MEMBER maxSpacing CONSTANT STORED false FINAL)
public:
    /// The screen corner the overlay is attached to. Tiles of people joining
    /// are added growing away from it.
    enum class Corner { TopLeft, TopRight, BottomLeft, BottomRight };
    Q_ENUM(Corner)

    static constexpr int minTileWidth = 80;
    static constexpr int maxTileWidth = 960;
    static constexpr int maxColumns = 8;
    static constexpr int maxSpacing = 32;

    explicit LayoutSettings(QObject *parent = nullptr)
        : SettingsGroup(QStringLiteral("layout"), parent)
    {
        captureDefaults();
    }

    /// QScreen::name() of the screen to use; empty means the primary screen.
    QString screenName() const { return m_screenName; }
    void setScreenName(const QString &name) { assign(m_screenName, name); }

    Corner corner() const { return m_corner; }
    void setCorner(Corner corner) { assign(m_corner, corner); }

    /// Distance from the corner, in logical pixels.
    int marginX() const { return m_marginX; }
    void setMarginX(int margin) { assign(m_marginX, std::clamp(margin, 0, 10000)); }
    int marginY() const { return m_marginY; }
    void setMarginY(int margin) { assign(m_marginY, std::clamp(margin, 0, 10000)); }

    /// Width of one tile in logical pixels; tiles are 16:9.
    int tileWidth() const { return m_tileWidth; }
    void setTileWidth(int width) { assign(m_tileWidth, std::clamp(width, minTileWidth, maxTileWidth)); }

    /// Tiles per row; 1 gives a vertical strip.
    int columns() const { return m_columns; }
    void setColumns(int columns) { assign(m_columns, std::clamp(columns, 1, maxColumns)); }

    int spacing() const { return m_spacing; }
    void setSpacing(int spacing) { assign(m_spacing, std::clamp(spacing, 0, maxSpacing)); }

    /// Where the top-left of an overlay of @p size lies on a screen of
    /// @p screen size with the current corner and margins.
    Q_INVOKABLE QPointF originFor(const QSizeF &size, const QSizeF &screen) const
    {
        const bool left = m_corner == Corner::TopLeft || m_corner == Corner::BottomLeft;
        const bool top = m_corner == Corner::TopLeft || m_corner == Corner::TopRight;
        const double x = left ? m_marginX : screen.width() - m_marginX - size.width();
        const double y = top ? m_marginY : screen.height() - m_marginY - size.height();
        return {std::clamp(x, 0.0, std::max(0.0, screen.width() - size.width())),
                std::clamp(y, 0.0, std::max(0.0, screen.height() - size.height()))};
    }

    /// The inverse: adopts the corner nearest to @p rect and the margins that
    /// put the overlay exactly there. Used after dragging the overlay around.
    Q_INVOKABLE void placeAt(const QRectF &rect, const QSizeF &screen)
    {
        const bool left = rect.center().x() < screen.width() / 2;
        const bool top = rect.center().y() < screen.height() / 2;
        setCorner(top ? (left ? Corner::TopLeft : Corner::TopRight) : (left ? Corner::BottomLeft : Corner::BottomRight));
        setMarginX(int(std::lround(left ? rect.left() : screen.width() - rect.right())));
        setMarginY(int(std::lround(top ? rect.top() : screen.height() - rect.bottom())));
    }

private:
    QString m_screenName;
    Corner m_corner = Corner::TopRight;
    int m_marginX = 24;
    int m_marginY = 24;
    int m_tileWidth = 240;
    int m_columns = 1;
    int m_spacing = 8;
};

} // namespace afterimage
