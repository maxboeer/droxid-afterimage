#pragma once

#include "discord/DiscordSource.h"
#include "overlay/OverlayWindow.h"

#include <QString>

class QCommandLineParser;

namespace dov {

/// All user-tunable configuration. Values come from, in rising priority:
/// built-in defaults, the config file, the command line.
struct Settings {
    // Where the overlay sits.
    OverlayPlacement placement;

    // How the tiles look.
    int tileWidth = 240; ///< Logical pixels; the height follows 16:9.
    int columns = 1; ///< Tiles per row; 1 gives a vertical strip.
    int spacing = 8;
    double opacity = 0.95;
    bool showNames = true;
    bool showParticipantsWithoutVideo = true;

    // What is captured from Discord.
    CaptureOptions capture;

    /// Path of the config file (~/.config/discord-overlay/discord-overlay.conf).
    static QString filePath();

    /// Defaults overlaid with the config file.
    static Settings load();
    void save() const;

    /// Registers the options that override settings, and applies them.
    static void addCommandLineOptions(QCommandLineParser &parser);
    void applyCommandLine(const QCommandLineParser &parser);

    static QString cornerName(Qt::Corner corner);
    static Qt::Corner cornerFromName(const QString &name, Qt::Corner fallback);
};

} // namespace dov
