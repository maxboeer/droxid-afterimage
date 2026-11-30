#include "shortcuts/KdeGlobalShortcuts.h"

#include <KGlobalAccel>

#include <QAction>
#include <QDBusConnection>
#include <QDBusConnectionInterface>

using namespace Qt::StringLiterals;

namespace dov {

KdeGlobalShortcuts::KdeGlobalShortcuts(QObject *parent)
    : GlobalShortcuts(parent)
{
    connect(KGlobalAccel::self(), &KGlobalAccel::globalShortcutChanged, this,
            [this](QAction *action, const QKeySequence &sequence) {
                const QString id = m_actions.key(action);
                if (!id.isEmpty())
                    Q_EMIT shortcutChangedExternally(id, sequence);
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
    QAction *&action = m_actions[actionId];
    if (!action) {
        action = new QAction(description, this);
        // KGlobalAccel identifies an action by component and object name.
        action->setObjectName(actionId);
        action->setProperty("componentName", u"discord-overlay"_s);
        action->setProperty("componentDisplayName", u"Discord Overlay"_s);
        connect(action, &QAction::triggered, this, [this, actionId] { Q_EMIT activated(actionId); });
    }
    const QList<QKeySequence> shortcuts = sequence.isEmpty() ? QList<QKeySequence>() : QList{sequence};
    // NoAutoloading: our settings decide, not what KGlobalAccel remembers
    // from an earlier run.
    KGlobalAccel::self()->setShortcut(action, shortcuts, KGlobalAccel::NoAutoloading);
}

} // namespace dov
