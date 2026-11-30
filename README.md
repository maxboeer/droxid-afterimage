# Droxid Afterimage

A camera overlay for Discord voice calls on Linux.

See the cameras and screen shares of everyone in your Discord voice call as
small tiles on top of whatever you are doing, including fullscreen games. The
tiles let every click through, so they never get in the way.

<p align="center">
  <img src="docs/images/overlay.png" alt="Six video and avatar tiles of a call" width="420">
</p>

- Live video of every participant, and a tile for each screen share you watch
- A coloured border around whoever is speaking; mute and deafen indicators
- Avatar tiles for people without a camera
- Move and resize the tiles with the mouse, started by a keyboard shortcut
- A settings window for everything: position, size, look, frame rate, shortcuts
- Works on KDE Plasma, Sway, Hyprland and other Wayland desktops, and on X11

This is an unofficial tool. It is not affiliated with or endorsed by Discord
Inc.

## Before you install

Discord offers no way for other programs to get the video of a call. Discord
Overlay therefore reads it out of the Discord desktop app running on your
computer. Two consequences you should know:

- **It modifies the Discord client**, by running a script inside it. Discord's
  terms of service do not allow client modifications; you use it at your own
  risk.
- **Discord has to be started with a local debugging port.** While Discord
  runs, any program and any user on your computer could use that port to
  control your Discord. Programs on other computers and web pages cannot.

[SECURITY.md](SECURITY.md) explains both in detail. The setup is one click in
the settings window and can be undone the same way.

You need the Discord desktop app (from Flathub or your distribution; the web
version in a browser does not work), and a desktop from the
[table below](#supported-desktops).

## Install

### Flatpak (any distribution)

Download `droxid-afterimage.flatpak` from the
[latest release](https://github.com/maxboeer/droxid-afterimage/releases/latest)
and install it:

    flatpak install --user droxid-afterimage.flatpak

It appears in your application menu as *Droxid Afterimage*. This is the way to go
on distributions whose own Qt is older than 6.8, such as Ubuntu 24.04.

### Arch Linux, Manjaro, EndeavourOS

Install [`droxid-afterimage`](https://aur.archlinux.org/packages/droxid-afterimage)
from the AUR, with an AUR helper such as `yay` or `paru`:

    yay -S droxid-afterimage

or by hand:

    git clone https://aur.archlinux.org/droxid-afterimage.git
    cd droxid-afterimage
    makepkg -si

### Debian, Ubuntu

Download the `.deb` for your release from the
[latest release](https://github.com/maxboeer/droxid-afterimage/releases/latest)
and install it:

    sudo apt install ./droxid-afterimage_*.deb

### Fedora, openSUSE

Download the `.rpm` for your release from the
[latest release](https://github.com/maxboeer/droxid-afterimage/releases/latest)
and install it:

    sudo dnf install ./droxid-afterimage-*.rpm       # Fedora
    sudo zypper install ./droxid-afterimage-*.rpm    # openSUSE

### Any other distribution: build from source

The install script installs the build dependencies with your package manager,
builds, and installs into `/usr/local`:

    git clone https://github.com/maxboeer/droxid-afterimage.git
    cd droxid-afterimage
    ./install.sh

`./install.sh --user` installs into `~/.local` instead, `./install.sh
--uninstall` removes it again, and `./install.sh --help` lists the options. It
needs Qt 6.8 or newer; on older distributions use the Flatpak.

## First start

1. Start **Droxid Afterimage** from your application menu. An icon appears in the
   system tray.
2. Right-click the tray icon and choose **Settings…**. On the **Discord** page,
   click **Set up Discord**.
3. Quit Discord completely (also from its tray icon) and start it again.
4. Join a voice call. The tiles appear in the top-right corner of your screen.

That is all; from now on the overlay connects by itself whenever both programs
run. To have it start with your session, switch on *Start with the session* on
the *Shortcuts & start-up* page.

## Using it

Everything is reachable from the tray icon's menu:

- **Move and resize…** dims the screen and lets you drag the tiles anywhere,
  resize them with the round handle, and choose how many sit in a row. Finish
  with *Done* or Esc. You can do this outside a call too; stand-in tiles are
  shown.
- **Settings…** opens the settings window. Changes apply immediately and are
  saved automatically.
- **Show overlay** hides and shows the tiles.

<p align="center">
  <img src="docs/images/settings.png" alt="The settings window" width="640">
</p>

### Keyboard shortcuts

On KDE Plasma two global shortcuts work everywhere, also inside a game. Change
them on the *Shortcuts & start-up* page or in System Settings.

| Default | Action |
|---|---|
| Meta+Alt+O | Start or finish moving and resizing |
| Meta+Alt+H | Show or hide the overlay |

On other desktops, bind these commands to keys in your desktop's own keyboard
settings. They talk to the running overlay:

    droxid-afterimage --toggle-edit
    droxid-afterimage --toggle

(With the Flatpak, write `flatpak run io.github.maxboeer.droxid_afterimage`
instead of `droxid-afterimage`.)

### Good to know

- Screen shares appear only for streams you are watching in Discord.
- Video quality, frame rate and sharpness are on the *Video* page. Higher
  values use more CPU time inside Discord.
- Discord normally stops receiving video 30 seconds after its window is
  hidden, for example behind a fullscreen game. The overlay keeps it going
  while it is showing video; this can be switched off on the *Video* page.

## Supported desktops

| Desktop | Works | Notes |
|---|---|---|
| KDE Plasma 6 (Wayland) | yes | Tested. Global shortcuts built in. |
| Sway, Hyprland, niri, COSMIC, Wayfire, labwc, river | expected | Same technique as on Plasma (layer-shell), but untested. Bind the commands above for shortcuts. |
| GNOME (Wayland) | limited | GNOME has no layer-shell; the overlay runs through XWayland. Untested; it may not stay above every fullscreen application. |
| X11 sessions | expected | Needs a compositing manager for transparency. Tested only under XWayland. |

Tested with the Discord Flatpak (stable). Discord from a distribution package
is supported by the same code but has not been tested.

If you try it on one of the untested combinations, a short report in the
[issues](https://github.com/maxboeer/droxid-afterimage/issues) is very
welcome, whether it works or not.

## Troubleshooting

**The settings window says "Not connected" or the overlay shows a setup
message.** Discord has to be restarted once after *Set up Discord*; closing its
window is not enough, quit it from its tray icon. With the Flatpak overlay and
a Discord installed from a distribution package, the setup cannot write
Discord's flags file from inside the sandbox: add the line
`--remote-debugging-port=0` to `~/.config/discord-flags.conf` yourself.

**Tiles show avatars but no video.** Check that the person's video shows in
Discord itself. Then start the overlay from a terminal with `droxid-afterimage
--verbose` and look for lines containing `could not capture` or `no frames`.

**Nothing works after a Discord update.** The overlay depends on internals of
the Discord app, which can change. Please open an issue with the output of
`droxid-afterimage --verbose`; `droxid-afterimage --self-test` (a generated test
video sent through Discord) helps to tell where it breaks.

**The tiles hide something I need to click.** They let clicks through, but they
still cover what is under them. Move them (Meta+Alt+O), make them smaller or
more transparent, or hide them (Meta+Alt+H).

**Where are the logs?** Started from a terminal, messages appear there.
Started from the menu, they go to the journal: `journalctl --user -f`.

## Uninstall

First remove the Discord setup on the *Discord* page of the settings window
(*Remove setup*) and restart Discord. Then remove the program the way you
installed it: `flatpak uninstall io.github.maxboeer.droxid_afterimage`,
your package manager, or `./install.sh --uninstall`. Your settings are in
`~/.config/droxid-afterimage` (Flatpak:
`~/.var/app/io.github.maxboeer.droxid_afterimage`).

## Contributing and documentation

Bug reports and pull requests are welcome; see
[CONTRIBUTING.md](CONTRIBUTING.md). For developers:

- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md): how it works and how the code
  is organised
- [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md): building, testing, debugging,
  conventions
- [docs/PACKAGING.md](docs/PACKAGING.md): packages and releases
- [SECURITY.md](SECURITY.md): security considerations and how to report a
  vulnerability

## Licence

Droxid Afterimage is free software, licensed under the
[GNU General Public License, version 3 or later](LICENSE).

Discord is a trademark of Discord Inc. This project is not affiliated with,
endorsed by or supported by Discord Inc.
