#include "app/Autostart.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace dov {

namespace {

/// Quotes an argument for the Exec key of a desktop entry.
QString execQuoted(const QString &argument)
{
    QString escaped = argument;
    escaped.replace(u'\\', "\\\\"_L1).replace(u'"', "\\\""_L1).replace(u'$', "\\$"_L1).replace(u'`', "\\`"_L1);
    return u'"' + escaped + u'"';
}

} // namespace

Autostart::Autostart()
    : Autostart(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/autostart"_L1,
                QCoreApplication::applicationFilePath())
{
}

Autostart::Autostart(QString directory, QString command)
    : m_directory(std::move(directory))
    , m_command(std::move(command))
{
}

QString Autostart::entryPath() const
{
    return m_directory + "/discord-overlay.desktop"_L1;
}

bool Autostart::isEnabled() const
{
    return QFile::exists(entryPath());
}

bool Autostart::setEnabled(bool enabled) const
{
    if (!enabled)
        return !QFile::exists(entryPath()) || QFile::remove(entryPath());

    if (!QDir().mkpath(m_directory))
        return false;
    QSaveFile file(entryPath());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;
    const QString entry = "[Desktop Entry]\nType=Application\nName=Discord Overlay\nExec="_L1 + execQuoted(m_command)
        + "\nIcon=camera-web\nX-GNOME-Autostart-enabled=true\n"_L1;
    return file.write(entry.toUtf8()) >= 0 && file.commit();
}

} // namespace dov
