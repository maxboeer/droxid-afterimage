# Discord Overlay

Shows the cameras and screen shares of everyone in your Discord voice call as a
transparent, click-through, always-on-top overlay on Linux, including on top of
fullscreen games.

Status: early. The overlay window, the tile UI and the whole transport from
Discord to the screen are implemented and tested with generated video, and the
overlay has been used in a real call with the Flatpak Discord client (stable
1.0.170) on KDE Plasma 6.8, including above a fullscreen application. Other
desktops and the native Discord package are untested.

## How it works

Discord has no API that exposes other participants' video, so the overlay asks
the running Discord desktop client for it:

1. Discord is started with a Chromium DevTools port (the one-time setup
   arranges that).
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
  web pages and other machines out but not local programs. *Remove setup* on
  the settings window's Discord page turns it off again.
- While the overlay shows video, it keeps Discord receiving video even when the
  Discord window is hidden (Discord would otherwise stop after 30 seconds).
  This can be turned off on the *Video* settings page.
- Screen shares appear only for streams you are watching in Discord.

## Requirements

Arch Linux packages:

    pacman -S --needed qt6-base qt6-declarative qt6-multimedia qt6-websockets \
        qt6-wayland layer-shell-qt kglobalaccel qqc2-desktop-style wayland \
        cmake ninja gcc

`layer-shell-qt` and `kglobalaccel` are optional at build time: without the
first only the X11 and plain window backends are built, without the second
there are no built-in global shortcuts. `qqc2-desktop-style` only makes the
settings window look native on Plasma.

## Build

    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build

## Use

    build/discord-overlay

A tray icon appears; the tiles appear when you are in a voice call. Everything
else is done from the tray menu:

- **Settings…** opens the settings window. All settings apply immediately and
  are saved automatically. The first visit should be to the *Discord* page:
  *Set up Discord* makes Discord start with the port the overlay connects to
  (then quit and restart Discord once).
- **Move and resize…** lets you drag the tiles anywhere on the screen, resize
  them with the round handle and choose how many sit in a row. Finish with
  *Done* or Esc.
- **Show overlay** hides and shows the tiles.

### Shortcuts

On KDE Plasma two global shortcuts are registered, changeable on the settings
window's *Shortcuts & start-up* page or in System Settings:

| Default | Action |
|---|---|
| Meta+Alt+O | Start or finish moving and resizing |
| Meta+Alt+H | Show or hide the overlay |

On other desktops, bind these commands in the desktop's own shortcut settings;
they talk to the running overlay:

    discord-overlay --toggle-edit
    discord-overlay --toggle
    discord-overlay --settings

### Command line

The command line is only needed for development and troubleshooting (`--help`
lists everything):

| Option | Meaning |
|---|---|
| `--self-test` | Show a generated test video that travels the whole path through Discord |
| `--verbose` | Log capture statistics |
| `--source mock` | A fake call, for trying the overlay without Discord |
| `--backend window` | Ordinary window instead of an overlay |
| `--config FILE` | Use another settings file |
| `--instance NAME` | Run a second, separate overlay next to the normal one |
| `--setup`, `--remove-setup` | The Discord setup without the settings window |

Settings are stored in `~/.config/discord-overlay/discord-overlay.conf`.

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

    src/core/       value types describing a call (CallState)
    src/settings/   Settings and its groups (SettingsGroup base class)
    src/discord/    DiscordSource (abstract) and its implementations:
                      MockDiscordSource, injected/InjectedDiscordSource
    src/discord/injected/
                    agent.js, DevTools client, agent WebSocket server,
                    DiscordInstallation (abstract; Flatpak, native)
    src/video/      FrameDecoder (abstract; image codecs), decode pipeline, router
    src/overlay/    OverlayWindow (abstract) and one subclass per windowing
                    technique, chosen by OverlayWindowFactory
    src/shortcuts/  GlobalShortcuts (abstract) and KdeGlobalShortcuts
    src/ui/         tile model, overlay scene (qml/), settings window
                    (qml/settings/)
    src/app/        composition root, the Overlay and App objects the user
                    interface talks to, remote control, autostart, setup
    tests/auto/     automated tests (-DBUILD_TESTING=ON, then ctest)
    tests/manual/   window backend test programs (-DDOV_BUILD_MANUAL_TESTS=ON)

Supporting another desktop means adding an `OverlayWindow` subclass (and, for
shortcuts, a `GlobalShortcuts` subclass) and a line in the respective factory;
another way to reach Discord is another `DiscordSource` subclass; a new setting
is one property in a settings group plus a row on a settings page.
