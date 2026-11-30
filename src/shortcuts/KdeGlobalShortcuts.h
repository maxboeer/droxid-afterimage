// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "shortcuts/GlobalShortcuts.h"

#include <QAction>

#include <map>
#include <memory>

namespace afterimage {

/// Global shortcuts on KDE Plasma (Wayland and X11) through KGlobalAccel.
/// The shortcuts also appear in System Settings > Shortcuts, where the user
/// may change them; such changes are reported back.
class KdeGlobalShortcuts : public GlobalShortcuts
{
    Q_OBJECT
public:
    explicit KdeGlobalShortcuts(QObject *parent = nullptr);

    /// Whether the KGlobalAccel service is running in this session.
    static bool isAvailable();

    QString backendName() const override;
    void setShortcut(const QString &actionId, const QString &description, const QKeySequence &sequence) override;

private:
    std::map<QString, std::unique_ptr<QAction>> m_actions;
};

} // namespace afterimage
