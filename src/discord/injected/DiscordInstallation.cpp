// SPDX-License-Identifier: GPL-3.0-or-later
#include "discord/injected/DiscordInstallation.h"

#include "core/AppInfo.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace afterimage {

namespace {

// Port 0 lets Chromium pick a free port on every start and announce it in
// <user-data-dir>/DevToolsActivePort, so no fixed, guessable port is opened.
constexpr QLatin1StringView debugPortFlag = "--remote-debugging-port=0"_L1;
constexpr QLatin1StringView debugPortFlagPrefix = "--remote-debugging-port"_L1;
constexpr QLatin1StringView marker = "# Added by droxid-afterimage: lets the overlay read the video of voice calls."_L1;

// Flags files hold a handful of short lines.
constexpr qint64 maxFlagsFileSize = qint64(256) * 1024;

QStringList readLines(const QString &path)
{
    // Regular files only: opening a FIFO or device someone put there would
    // block the user interface.
    if (!QFileInfo(path).isFile())
        return {};
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    return QString::fromUtf8(file.read(maxFlagsFileSize)).split(u'\n');
}

bool writeLines(const QString &path, QStringList lines, QString *error)
{
    while (!lines.isEmpty() && lines.constLast().trimmed().isEmpty())
        lines.removeLast();

    if (!QDir().mkpath(QFileInfo(path).absolutePath())) {
        if (error)
            *error = u"Could not create the directory for %1."_s.arg(path);
        return false;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)
        || file.write(lines.join(u'\n').toUtf8() + '\n') < 0 || !file.commit()) {
        if (error)
            *error = u"Could not write %1: %2"_s.arg(path, file.errorString());
        return false;
    }
    return true;
}

bool isDebugPortLine(const QString &line)
{
    return line.trimmed().startsWith(debugPortFlagPrefix);
}

} // namespace

DiscordInstallation::~DiscordInstallation() = default;

std::optional<quint16> DiscordInstallation::announcedDebugPort() const
{
    // Chromium writes two lines: the port and the browser target's path.
    const QString path = userDataDir() + "/DevToolsActivePort"_L1;
    if (!QFileInfo(path).isFile())
        return std::nullopt;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return std::nullopt;
    bool ok = false;
    const uint port = file.readLine(16).trimmed().toUInt(&ok);
    if (!ok || port == 0 || port > 65535)
        return std::nullopt;
    return quint16(port);
}

bool DiscordInstallation::isDebugPortConfigured() const
{
    const QStringList lines = readLines(flagsFilePath());
    return std::any_of(lines.cbegin(), lines.cend(), isDebugPortLine);
}

bool DiscordInstallation::configureDebugPort(QString *error) const
{
    if (isDebugPortConfigured())
        return true;
    QStringList lines = readLines(flagsFilePath());
    lines << marker << debugPortFlag;
    return writeLines(flagsFilePath(), lines, error);
}

bool DiscordInstallation::unconfigureDebugPort(QString *error) const
{
    if (!QFileInfo::exists(flagsFilePath()))
        return true;
    // Remove exactly what configureDebugPort() wrote: the marker and the flag
    // after it. A debugging port the user set up themselves stays.
    QStringList lines = readLines(flagsFilePath());
    bool changed = false;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        if (lines.at(i).trimmed() != marker)
            continue;
        lines.removeAt(i);
        if (i < lines.size() && lines.at(i).trimmed() == debugPortFlag)
            lines.removeAt(i);
        changed = true;
        --i;
    }
    return !changed || writeLines(flagsFilePath(), lines, error);
}

std::vector<std::unique_ptr<DiscordInstallation>> DiscordInstallation::detect()
{
    std::vector<std::unique_ptr<DiscordInstallation>> candidates;
    candidates.push_back(std::make_unique<FlatpakDiscordInstallation>(u"com.discordapp.Discord"_s, u"discord"_s));
    candidates.push_back(std::make_unique<FlatpakDiscordInstallation>(u"com.discordapp.DiscordCanary"_s, u"discordcanary"_s));
    candidates.push_back(std::make_unique<NativeDiscordInstallation>(u"discord"_s));
    candidates.push_back(std::make_unique<NativeDiscordInstallation>(u"discord-ptb"_s));
    candidates.push_back(std::make_unique<NativeDiscordInstallation>(u"discord-canary"_s));

    std::erase_if(candidates, [](const auto &installation) { return !installation->isPresent(); });
    return candidates;
}

// ---------------------------------------------------------------- Flatpak

FlatpakDiscordInstallation::FlatpakDiscordInstallation(QString appId, QString profileName)
    : m_appId(std::move(appId))
    , m_profileName(std::move(profileName))
{
}

QString FlatpakDiscordInstallation::description() const
{
    return u"Discord (Flatpak %1)"_s.arg(m_appId);
}

QString FlatpakDiscordInstallation::configDir() const
{
    return QDir::homePath() + "/.var/app/"_L1 + m_appId + "/config"_L1;
}

bool FlatpakDiscordInstallation::isPresent() const
{
    // The per-app data directory appears on first launch and is the same for
    // user and system installs, so no call to the flatpak tool is needed.
    return QFileInfo(configDir()).isDir();
}

QString FlatpakDiscordInstallation::userDataDir() const
{
    return configDir() + u'/' + m_profileName;
}

QString FlatpakDiscordInstallation::flagsFilePath() const
{
    return configDir() + "/discord-flags.conf"_L1;
}

QString FlatpakDiscordInstallation::launchCommand() const
{
    return u"flatpak run %1"_s.arg(m_appId);
}

// ----------------------------------------------------------------- native

NativeDiscordInstallation::NativeDiscordInstallation(QString binaryName)
    : m_binaryName(std::move(binaryName))
{
}

QString NativeDiscordInstallation::description() const
{
    return u"Discord (%1)"_s.arg(m_binaryName);
}

bool NativeDiscordInstallation::isPresent() const
{
    // From inside a Flatpak the host's programs are invisible; the profile
    // directory Discord creates on first start is the evidence then.
    return !QStandardPaths::findExecutable(m_binaryName).isEmpty() || QFileInfo(userDataDir()).isDir();
}

QString NativeDiscordInstallation::userDataDir() const
{
    // "discord-ptb" keeps its profile in "discordptb".
    QString profile = m_binaryName;
    profile.remove(u'-');
    return appinfo::hostConfigDir() + u'/' + profile;
}

QString NativeDiscordInstallation::flagsFilePath() const
{
    return appinfo::hostConfigDir() + u'/' + m_binaryName + "-flags.conf"_L1;
}

QString NativeDiscordInstallation::launchCommand() const
{
    return m_binaryName;
}

} // namespace afterimage
