// SPDX-License-Identifier: GPL-3.0-or-later
#include "shortcuts/KdeGlobalShortcuts.h"

#include "core/AppInfo.h"

#include <KGlobalAccel>

#include <QDBusConnection>
#include <QDBusConnectionInterface>

using namespace Qt::StringLiterals;

namespace afterimage {

KdeGlobalShortcuts::KdeGlobalShortcuts(QObject *parent)
    : GlobalShortcuts(parent)
{
    connect(KGlobalAccel::self(), &KGlobalAccel::globalShortcutChanged, this,
            [this](QAction *action, const QKeySequence &sequence) {
                for (const auto &[id, ours] : m_actions) {
                    if (ours.get() == action)
                        Q_EMIT shortcutChangedExternally(id, sequence);
                }
            });
}

bool KdeGlobalShortcuts::isAvailable()
{
    const QDBusConnection bus = QDBusConnection::sessionBus();
    return bus.isConnected() && bus.interface()->isServiceRegistered(u"org.kde.kglobalaccel"_s);
}

QString KdeGlobalShortcuts::backendName() const
{
    return u"KGlobalAccel"_s;
}

void KdeGlobalShortcuts::setShortcut(const QString &actionId, const QString &description,
                                     const QKeySequence &sequence)
{
    std::unique_ptr<QAction> &action = m_actions[actionId];
    if (!action) {
        action = std::make_unique<QAction>(description);
        // KGlobalAccel identifies an action by component and object name.
        action->setObjectName(actionId);
        // The desktop entry name, so that System Settings shows the
        // shortcuts under the application with its icon.
        action->setProperty("componentName", appinfo::id());
        action->setProperty("componentDisplayName", u"Droxid Afterimage"_s);
        connect(action.get(), &QAction::triggered, this, [this, actionId] { Q_EMIT activated(actionId); });
    }
    const QList<QKeySequence> shortcuts = sequence.isEmpty() ? QList<QKeySequence>() : QList{sequence};
    // NoAutoloading: our settings decide, not what KGlobalAccel remembers
    // from an earlier run.
    KGlobalAccel::self()->setShortcut(action.get(), shortcuts, KGlobalAccel::NoAutoloading);
}

} // namespace afterimage
