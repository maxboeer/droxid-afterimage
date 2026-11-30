// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/RemoteControl.h"

#include "core/AppInfo.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>

using namespace Qt::StringLiterals;

namespace afterimage {

namespace {

const QString objectPath = u"/Control"_s;
const QString interfaceName = QStringLiteral(AFTERIMAGE_APP_ID ".Control");

QString serviceNameFor(const QString &instanceName)
{
    // The application ID itself, which a Flatpak may own without extra permission.
    QString name = appinfo::id();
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

RemoteControl::Registration RemoteControl::registerInstance()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected())
        return Registration::Unavailable;
    if (!bus.registerService(m_serviceName))
        return Registration::AlreadyRunning;
    if (!bus.registerObject(objectPath, this, QDBusConnection::ExportScriptableSlots))
        return Registration::Unavailable;
    return Registration::Registered;
}

bool RemoteControl::send(const QString &command, const QString &instanceName)
{
    QDBusInterface remote(serviceNameFor(instanceName), objectPath, interfaceName, QDBusConnection::sessionBus());
    if (!remote.isValid())
        return false;
    return remote.call(command).type() != QDBusMessage::ErrorMessage;
}

} // namespace afterimage
