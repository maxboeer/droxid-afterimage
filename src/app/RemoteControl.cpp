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
    // Only characters that are valid in a D-Bus name element are kept.
    QString suffix;
    for (const QChar c : instanceName) {
        if ((c >= u'a' && c <= u'z') || (c >= u'A' && c <= u'Z') || (c >= u'0' && c <= u'9') || c == u'_')
            suffix += c;
    }
    if (!suffix.isEmpty())
        name += u".i"_s + suffix; // an element must not start with a digit
    return name;
}

} // namespace

RemoteControl::RemoteControl(const QString &instanceName, QObject *parent)
    : QObject(parent)
    , m_serviceName(serviceNameFor(instanceName))
{
}

QString RemoteControl::serviceName(const QString &instanceName)
{
    return serviceNameFor(instanceName);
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
