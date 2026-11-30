// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "settings/SettingsGroup.h"

namespace afterimage {

/// Who gets a tile.
class ParticipantSettings : public SettingsGroup
{
    Q_OBJECT
    QML_ANONYMOUS
    Q_PROPERTY(bool showSelf READ showSelf WRITE setShowSelf NOTIFY changed FINAL)
    Q_PROPERTY(bool showWithoutVideo READ showWithoutVideo WRITE setShowWithoutVideo NOTIFY changed FINAL)
    Q_PROPERTY(bool showScreenShares READ showScreenShares WRITE setShowScreenShares NOTIFY changed FINAL)
public:
    explicit ParticipantSettings(QObject *parent = nullptr)
        : SettingsGroup(QStringLiteral("participants"), parent)
    {
        captureDefaults();
    }

    /// Whether the local user appears in the overlay.
    bool showSelf() const { return m_showSelf; }
    void setShowSelf(bool show) { assign(m_showSelf, show); }

    /// Whether people without a camera get an avatar tile.
    bool showWithoutVideo() const { return m_showWithoutVideo; }
    void setShowWithoutVideo(bool show) { assign(m_showWithoutVideo, show); }

    /// Whether screen shares being watched get their own tile.
    bool showScreenShares() const { return m_showScreenShares; }
    void setShowScreenShares(bool show) { assign(m_showScreenShares, show); }

private:
    bool m_showSelf = true;
    bool m_showWithoutVideo = true;
    bool m_showScreenShares = true;
};

} // namespace afterimage
