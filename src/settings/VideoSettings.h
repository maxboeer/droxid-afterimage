// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "settings/SettingsGroup.h"

#include <algorithm>

namespace afterimage {

/// How video is captured inside Discord: the trade-off between picture
/// quality and the CPU time taken away from whatever else is running.
class VideoSettings : public SettingsGroup
{
    Q_OBJECT
    QML_ANONYMOUS
    Q_PROPERTY(int framesPerSecond READ framesPerSecond WRITE setFramesPerSecond NOTIFY changed FINAL)
    Q_PROPERTY(double quality READ quality WRITE setQuality NOTIFY changed FINAL)
    Q_PROPERTY(double resolutionScale READ resolutionScale WRITE setResolutionScale NOTIFY changed FINAL)
    Q_PROPERTY(bool keepVideoWhileHidden READ keepVideoWhileHidden WRITE setKeepVideoWhileHidden NOTIFY changed FINAL)
public:
    explicit VideoSettings(QObject *parent = nullptr)
        : SettingsGroup(QStringLiteral("video"), parent)
    {
        captureDefaults();
    }

    /// 5 .. 60.
    int framesPerSecond() const { return m_framesPerSecond; }
    void setFramesPerSecond(int fps) { assign(m_framesPerSecond, std::clamp(fps, 5, 60)); }

    /// Compression quality of the transferred pictures, 0.3 .. 1.
    double quality() const { return m_quality; }
    void setQuality(double quality) { assign(m_quality, std::clamp(quality, 0.3, 1.0)); }

    /// Captured size relative to the size a tile has on screen, 0.5 .. 2.
    /// 1 is exact; more gives a slightly sharper picture for more CPU time.
    double resolutionScale() const { return m_resolutionScale; }
    void setResolutionScale(double scale) { assign(m_resolutionScale, std::clamp(scale, 0.5, 2.0)); }

    /// Keep Discord receiving video while its own window is hidden (Discord
    /// stops after 30 seconds otherwise, e.g. behind a fullscreen game).
    bool keepVideoWhileHidden() const { return m_keepVideoWhileHidden; }
    void setKeepVideoWhileHidden(bool keep) { assign(m_keepVideoWhileHidden, keep); }

private:
    int m_framesPerSecond = 20;
    double m_quality = 0.75;
    double m_resolutionScale = 1.0;
    bool m_keepVideoWhileHidden = true;
};

} // namespace afterimage
