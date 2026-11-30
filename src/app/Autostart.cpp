// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/Autostart.h"

#include "core/AppInfo.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace afterimage {

namespace {

/// Quotes one argument for the Exec key of a desktop entry, following the
/// Desktop Entry Specification: inside double quotes, the double quote,
/// backtick, dollar sign and backslash are escaped with a backslash; then,
/// because Exec is a "string" value, every backslash is doubled once more;
/// and % becomes %% so that it is not taken for a field code.
QString execQuoted(const QString &argument)
{
    QString quoted;
    for (const QChar c : argument) {
        if (c == u'"' || c == u'`' || c == u'$' || c == u'\\')
            quoted += u'\\';
        quoted += c;
    }
    quoted.replace(u'\\', "\\\\"_L1);
    quoted.replace(u'%', "%%"_L1);
    return u'"' + quoted + u'"';
}

/// A path with control characters (a newline would start a new key) can not
/// be written into a desktop entry safely.
bool isRepresentable(const QString &command)
{
    return !command.isEmpty()
        && std::none_of(command.cbegin(), command.cend(), [](QChar c) { return c.category() == QChar::Other_Control; });
}

} // namespace

Autostart::Autostart()
    : m_directory(appinfo::hostConfigDir() + "/autostart"_L1)
    // Inside a Flatpak the executable's path means nothing to the session
    // that reads the entry; there the program is started through flatpak.
    , m_command(appinfo::isFlatpak() ? QString() : QCoreApplication::applicationFilePath())
{
}

Autostart::Autostart(QString directory, QString command)
    : m_directory(std::move(directory))
    , m_command(std::move(command))
{
}

QString Autostart::entryPath() const
{
    return m_directory + u'/' + appinfo::id() + ".desktop"_L1;
}

bool Autostart::isEnabled() const
{
    return QFile::exists(entryPath());
}

bool Autostart::setEnabled(bool enabled) const
{
    if (!enabled)
        return !QFile::exists(entryPath()) || QFile::remove(entryPath());

    const QString exec = m_command.isEmpty() ? appinfo::launchCommand() : execQuoted(m_command);
    if ((!m_command.isEmpty() && !isRepresentable(m_command)) || !QDir().mkpath(m_directory))
        return false;
    QSaveFile file(entryPath());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;
    const QString entry = "[Desktop Entry]\nType=Application\nName=Droxid Afterimage\nExec="_L1 + exec + "\nIcon="_L1
        + appinfo::id() + "\nX-GNOME-Autostart-enabled=true\n"_L1;
    return file.write(entry.toUtf8()) >= 0 && file.commit();
}

} // namespace afterimage
