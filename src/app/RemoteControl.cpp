#include "app/RemoteControl.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>

using namespace Qt::StringLiterals;

namespace dov {

namespace {

const QString objectPath = u"/Control"_s;
const QString interfaceName = u"io.github.discordoverlay.Control"_s;

QString serviceNameFor(const QString &instanceName)
{
    QString name = u"io.github.discordoverlay"_s;
    if (!instanceName.isEmpty())
        name += u'.' + instanceName;
    return name;
}

} // namespace

RemoteControl::RemoteControl(const QString &instanceName, QObject *parent)
    : QObject(parent)
    , m_serviceName(serviceNameFor(instanceName))
{
}

bool RemoteControl::registerInstance()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected() || !bus.registerService(m_serviceName))
        return false;
    return bus.registerObject(objectPath, this, QDBusConnection::ExportScriptableSlots);
}

bool RemoteControl::send(const QString &command, const QString &instanceName)
{
    QDBusInterface remote(serviceNameFor(instanceName), objectPath, interfaceName, QDBusConnection::sessionBus());
    if (!remote.isValid())
        return false;
    return remote.call(command).type() != QDBusMessage::ErrorMessage;
}

} // namespace dov
