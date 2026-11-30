# Contributing

Thanks for wanting to help. This page is the short version; the details are in
the documents it links to.

## Reporting a problem

Open an issue at
<https://github.com/maxboeer/linux-discord-overlay/issues> and include:

- your distribution and desktop (for example "Fedora 43, GNOME on Wayland"),
- how Discord is installed (Flatpak, distribution package, tarball) and its
  version,
- how the overlay is installed (Flatpak, package, built from source) and its
  version (`discord-overlay --version`),
- what you expected and what happened,
- the log of a run with `--verbose` (start it from a terminal; see the
  troubleshooting section of the [README](README.md)).

The overlay depends on internals of the Discord client. When a Discord update
breaks it, the log line `attached to Discord; stream registry: … visibility
manager: …` is the most useful thing to include.

Security problems are reported privately, see [SECURITY.md](SECURITY.md).

## Working on the code

- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md): how the program is structured,
  what the injected script relies on inside Discord, and where to add support
  for another desktop, another way Discord is packaged, or a new setting.
- [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md): building, running a development
  copy next to an installed overlay, the tests, debugging, and the coding
  conventions.
- [docs/PACKAGING.md](docs/PACKAGING.md): the packages, how they are built and
  how a release is made.

## Pull requests

- Keep a pull request to one topic, with commits that each do one thing and
  explain why in their message.
- Build with `-DBUILD_TESTING=ON` and run `ctest`; add or extend a test for
  what you change where that is possible.
- Say how you tested, and on which desktop. Much of this program can only be
  verified on a real compositor with a real Discord client, so "tested on
  Hyprland 0.5x with Discord Flatpak 1.0.x, in a call with two people" is
  valuable information.
- New support for a desktop or a packaging goes into a new subclass of the
  matching abstract class rather than into conditions spread through existing
  code (see the table at the end of the architecture document).

## Licence

Discord Overlay is licensed under the GNU General Public License, version 3 or
(at your option) any later version. By contributing you agree that your
contribution is licensed under the same terms. New source files start with
`SPDX-License-Identifier: GPL-3.0-or-later`.

Discord is a trademark of Discord Inc. This project is not affiliated with or
endorsed by Discord Inc.
