# Discord Overlay

Shows the cameras and screen shares of everyone in your Discord voice call as a
transparent, click-through, always-on-top overlay on Linux, including on top of
fullscreen games.

Status: early. The overlay window, the tile UI and the whole transport from
Discord to the screen are implemented and tested with generated video, and the
overlay attaches to a logged-in Discord client (Flatpak, stable 1.0.170) and
finds what it needs there. Capturing the video of a real call has not been
tried yet.

## How it works

Discord has no API that exposes other participants' video, so the overlay asks
the running Discord desktop client for it:

1. Discord is started with a Chromium DevTools port (`--setup` arranges that).
2. The overlay attaches to that port and evaluates a script (`agent.js`) in
   Discord's main window.
3. The script reads the call from Discord's own data stores, takes each
   participant's video stream, scales it down to tile size in a worker thread
   and sends JPEG frames to the overlay over a WebSocket on `127.0.0.1`.
4. The overlay decodes the frames and draws the tiles in a window on the
   compositor's overlay layer with an empty input region.

Nothing is written into Discord's installation, and the script removes itself
when the overlay exits.

## Things you should know before using it

- **Discord's terms of service** forbid modifying the client. Running a script
  inside it falls under that, like every client mod does. Use it at your own
  risk.
- **The DevTools port** is reachable by every program running under your user
  account while Discord runs, and gives full control over your Discord session.
  It listens on `127.0.0.1` only and uses a random port per start, which keeps
  web pages and other machines out but not local programs.
  `discord-overlay --remove-setup` turns it off again.
- While the overlay shows video, it keeps Discord receiving video even when the
  Discord window is hidden (Discord would otherwise stop after 30 seconds).
  `--no-background-video` disables that.
- Screen shares appear only for streams you are watching in Discord.

## Requirements

Arch Linux packages:

    pacman -S --needed qt6-base qt6-declarative qt6-multimedia qt6-websockets \
        qt6-wayland layer-shell-qt wayland cmake ninja gcc

`layer-shell-qt` is optional at build time; without it only the X11 and plain
window backends are built.

## Build

    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build

## Use

    build/discord-overlay --setup      # once; then quit and restart Discord
    build/discord-overlay              # tiles appear when you are in a call

A tray icon offers show/hide and quit. `discord-overlay --self-test` shows a
generated test video that travels the whole path through Discord, which tells
you whether the connection works without having to be in a call.

Useful options (`--help` lists all):

| Option | Meaning |
|---|---|
| `--corner top-right` | Screen corner: `top-left`, `top-right`, `bottom-left`, `bottom-right` |
| `--margin 24,24` | Distance from that corner |
| `--screen DP-2` | Which screen (`--list-screens` prints the names) |
| `--tile-width 240` | Tile width in pixels; video is captured at exactly this size |
| `--columns 1` | Tiles per row |
| `--video-only` | Hide participants without camera or screen share |
| `--fps 20` | Frames per second per video |
| `--source mock` | A fake call, for trying the overlay without Discord |
| `--backend window` | Ordinary window instead of an overlay, for development |
| `--verbose` | Log capture statistics |

The same settings can be made permanent in
`~/.config/discord-overlay/discord-overlay.conf` (sections `overlay`, `tiles`,
`capture`; see `src/core/Settings.cpp` for the keys).

When started from a terminal, messages go to the terminal. Otherwise Qt sends
them to the journal (`journalctl --user -f`), unless `QT_FORCE_STDERR_LOGGING=1`
is set.

## Desktop support

| Session | Backend | State |
|---|---|---|
| KDE Plasma 6 (Wayland), Sway, Hyprland, niri, COSMIC, Wayfire, labwc, river | `layer-shell` | tested on Plasma 6.8: above fullscreen windows, click-through |
| X11 sessions; GNOME on Wayland (through XWayland) | `x11` | tested under XWayland on Plasma 6.8 only |
| anything else | `window` | ordinary window |

## Code layout

    src/core/       value types (CallState) and settings
    src/discord/    DiscordSource (abstract) and its implementations:
                      MockDiscordSource, injected/InjectedDiscordSource
    src/discord/injected/
                    agent.js, DevTools client, agent WebSocket server,
                    DiscordInstallation (abstract; Flatpak, native)
    src/video/      FrameDecoder (abstract; image codecs), decode pipeline, router
    src/overlay/    OverlayWindow (abstract) and one subclass per windowing
                    technique, chosen by OverlayWindowFactory
    src/ui/         tile model, QML scene
    src/app/        composition root, command line actions
    tests/auto/     automated tests (-DBUILD_TESTING=ON, then ctest)
    tests/manual/   window backend test programs (-DDOV_BUILD_MANUAL_TESTS=ON)

Adding a desktop means adding an `OverlayWindow` subclass and a line in
`OverlayWindowFactory`; adding another way to reach Discord means adding a
`DiscordSource` subclass.
