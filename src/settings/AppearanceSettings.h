// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "settings/SettingsGroup.h"

#include <QColor>

#include <algorithm>

namespace afterimage {

/// How a tile looks.
class AppearanceSettings : public SettingsGroup
{
    Q_OBJECT
    QML_ANONYMOUS
    Q_PROPERTY(double opacity READ opacity WRITE setOpacity NOTIFY changed FINAL)
    Q_PROPERTY(int cornerRadius READ cornerRadius WRITE setCornerRadius NOTIFY changed FINAL)
    Q_PROPERTY(bool showNames READ showNames WRITE setShowNames NOTIFY changed FINAL)
    Q_PROPERTY(int nameSize READ nameSize WRITE setNameSize NOTIFY changed FINAL)
    Q_PROPERTY(bool showStatusIcons READ showStatusIcons WRITE setShowStatusIcons NOTIFY changed FINAL)
    Q_PROPERTY(QColor speakingColor READ speakingColor WRITE setSpeakingColor NOTIFY changed FINAL)
    Q_PROPERTY(int speakingBorderWidth READ speakingBorderWidth WRITE setSpeakingBorderWidth NOTIFY changed FINAL)
    Q_PROPERTY(QColor tileColor READ tileColor WRITE setTileColor NOTIFY changed FINAL)
public:
    explicit AppearanceSettings(QObject *parent = nullptr)
        : SettingsGroup(QStringLiteral("appearance"), parent)
    {
        captureDefaults();
    }

    /// 0.1 .. 1.
    double opacity() const { return m_opacity; }
    void setOpacity(double opacity) { assign(m_opacity, std::clamp(opacity, 0.1, 1.0)); }

    /// In pixels, 0 .. 48.
    int cornerRadius() const { return m_cornerRadius; }
    void setCornerRadius(int radius) { assign(m_cornerRadius, std::clamp(radius, 0, 48)); }

    bool showNames() const { return m_showNames; }
    void setShowNames(bool show) { assign(m_showNames, show); }

    /// Font size of the name labels in pixels.
    int nameSize() const { return m_nameSize; }
    void setNameSize(int size) { assign(m_nameSize, std::clamp(size, 8, 32)); }

    /// The muted / deafened badges.
    bool showStatusIcons() const { return m_showStatusIcons; }
    void setShowStatusIcons(bool show) { assign(m_showStatusIcons, show); }

    QColor speakingColor() const { return m_speakingColor; }
    void setSpeakingColor(const QColor &color)
    {
        if (color.isValid())
            assign(m_speakingColor, color);
    }

    /// In pixels; 0 turns the speaking border off.
    int speakingBorderWidth() const { return m_speakingBorderWidth; }
    void setSpeakingBorderWidth(int width) { assign(m_speakingBorderWidth, std::clamp(width, 0, 12)); }

    /// Background of person tiles, visible wherever no video is drawn.
    /// Screen share tiles always use a fixed dark colour.
    QColor tileColor() const { return m_tileColor; }
    void setTileColor(const QColor &color)
    {
        if (color.isValid())
            assign(m_tileColor, color);
    }

private:
    double m_opacity = 0.95;
    int m_cornerRadius = 10;
    bool m_showNames = true;
    int m_nameSize = 12;
    bool m_showStatusIcons = true;
    QColor m_speakingColor{0x23, 0xa5, 0x5a};
    int m_speakingBorderWidth = 3;
    QColor m_tileColor{0x2b, 0x2d, 0x31};
};

} // namespace afterimage
