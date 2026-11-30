// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QString>

#include <memory>
#include <optional>
#include <vector>

namespace afterimage {

/// One way Discord can be installed on this machine.
///
/// The injected source needs two things from an installation: where the
/// client keeps its profile (Chromium writes the DevTools port it listens on
/// into that directory) and how to make the client start with a DevTools port
/// in the first place. Both differ per packaging, hence the subclasses.
class DiscordInstallation
{
public:
    virtual ~DiscordInstallation();

    /// For messages to the user, e.g. "Discord (Flatpak)".
    virtual QString description() const = 0;

    /// Whether this installation exists on the machine.
    virtual bool isPresent() const = 0;

    /// The Chromium user-data directory of the client.
    virtual QString userDataDir() const = 0;

    /// The file whose lines the launcher passes to Discord as command line
    /// arguments.
    virtual QString flagsFilePath() const = 0;

    /// The command a user runs to start this installation.
    virtual QString launchCommand() const = 0;

    /// The DevTools port the running (or last run) client announced, if any.
    /// A stale value is possible after a crash; callers must verify the port.
    std::optional<quint16> announcedDebugPort() const;

    /// Whether the launcher is already set up to open a DevTools port.
    bool isDebugPortConfigured() const;

    /// Adds the DevTools flag to the launcher's flags file. Takes effect the
    /// next time Discord starts. Returns false and sets @p error on failure.
    bool configureDebugPort(QString *error) const;

    /// Removes what configureDebugPort() added. A debugging port the user
    /// configured themselves is left alone.
    bool unconfigureDebugPort(QString *error) const;

    /// All installations found on this machine.
    static std::vector<std::unique_ptr<DiscordInstallation>> detect();
};

/// Discord from Flathub. The sandbox keeps the profile under ~/.var/app/<id>,
/// and the Flatpak's launcher script reads extra arguments from
/// discord-flags.conf in the sandbox's config directory.
class FlatpakDiscordInstallation : public DiscordInstallation
{
public:
    /// @param appId e.g. "com.discordapp.Discord"
    /// @param profileName directory name of the profile, e.g. "discord"
    FlatpakDiscordInstallation(QString appId, QString profileName);

    QString description() const override;
    bool isPresent() const override;
    QString userDataDir() const override;
    QString flagsFilePath() const override;
    QString launchCommand() const override;

private:
    QString configDir() const;

    QString m_appId;
    QString m_profileName;
};

/// Discord installed on the host (distribution package or tarball). The Arch
/// Linux package's launcher reads extra arguments from
/// ~/.config/discord-flags.conf.
class NativeDiscordInstallation : public DiscordInstallation
{
public:
    /// @param binaryName e.g. "discord-ptb"; the profile directory is this
    ///        name without hyphens ("discordptb")
    explicit NativeDiscordInstallation(QString binaryName);

    QString description() const override;
    bool isPresent() const override;
    QString userDataDir() const override;
    QString flagsFilePath() const override;
    QString launchCommand() const override;

private:
    QString m_binaryName;
};

} // namespace afterimage
