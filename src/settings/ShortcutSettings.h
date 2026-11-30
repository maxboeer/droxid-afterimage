// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "settings/SettingsGroup.h"

namespace afterimage {

/// Keyboard shortcuts that work while any other application has the focus.
/// Values are key sequences in QKeySequence::PortableText form; empty means
/// "no shortcut".
class ShortcutSettings : public SettingsGroup
{
    Q_OBJECT
    QML_ANONYMOUS
    Q_PROPERTY(QString editLayout READ editLayout WRITE setEditLayout NOTIFY changed FINAL)
    Q_PROPERTY(QString toggleOverlay READ toggleOverlay WRITE setToggleOverlay NOTIFY changed FINAL)
public:
    explicit ShortcutSettings(QObject *parent = nullptr)
        : SettingsGroup(QStringLiteral("shortcuts"), parent)
    {
        captureDefaults();
    }

    /// Starts and ends moving / resizing the overlay.
    QString editLayout() const { return m_editLayout; }
    void setEditLayout(const QString &sequence) { assign(m_editLayout, sequence); }

    /// Shows and hides the overlay.
    QString toggleOverlay() const { return m_toggleOverlay; }
    void setToggleOverlay(const QString &sequence) { assign(m_toggleOverlay, sequence); }

private:
    QString m_editLayout = QStringLiteral("Meta+Alt+O");
    QString m_toggleOverlay = QStringLiteral("Meta+Alt+H");
};

} // namespace afterimage
