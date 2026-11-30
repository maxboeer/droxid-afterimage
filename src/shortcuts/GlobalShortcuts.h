// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QKeySequence>
#include <QObject>
#include <QString>

#include <memory>

namespace afterimage {

/// Keyboard shortcuts that fire while any application has the focus.
///
/// On Wayland an application can not grab keys itself; it has to ask the
/// desktop. How differs per desktop, so each one that offers a way gets a
/// subclass, and create() returns the one that fits the running session, or
/// nullptr where there is none. Without a backend the same actions are still
/// reachable through RemoteControl (`droxid-afterimage --toggle-edit`), which
/// the user can bind in the desktop's own shortcut settings.
class GlobalShortcuts : public QObject
{
    Q_OBJECT
public:
    ~GlobalShortcuts() override;

    /// For logs, e.g. "KGlobalAccel".
    virtual QString backendName() const = 0;

    /// Binds @p sequence to the action, replacing its previous binding. An
    /// empty sequence unbinds it. @p description is shown to the user in the
    /// desktop's shortcut settings.
    virtual void setShortcut(const QString &actionId, const QString &description, const QKeySequence &sequence) = 0;

    /// The backend for the running desktop session, or nullptr.
    static std::unique_ptr<GlobalShortcuts> create();

Q_SIGNALS:
    void activated(const QString &actionId);
    /// The user changed the binding outside the overlay (desktop settings).
    void shortcutChangedExternally(const QString &actionId, const QKeySequence &sequence);

protected:
    explicit GlobalShortcuts(QObject *parent = nullptr);
};

} // namespace afterimage
