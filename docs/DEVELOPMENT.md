# Development

How to build, run, test and debug Droxid Afterimage. The design is described in
[ARCHITECTURE.md](ARCHITECTURE.md).

## Building

Requirements: a C++23 compiler, CMake 3.25 or newer, Qt 6.8 or newer (Base,
Declarative, Multimedia, WebSockets, and their QML modules), and optionally
LayerShellQt (Wayland overlay), KF6 GlobalAccel (KDE shortcuts) and
wayland-client (layer-shell detection). `packaging/install-build-deps.sh`
installs them on the supported distributions.

    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug \
        -DBUILD_TESTING=ON -DAFTERIMAGE_BUILD_MANUAL_TESTS=ON
    cmake --build build

CMake options:

| Option | Default | Meaning |
|---|---|---|
| `BUILD_TESTING` | `OFF` | Build the automated tests |
| `AFTERIMAGE_BUILD_MANUAL_TESTS` | `OFF` | Build the window test programs in `tests/manual/` |
| `AFTERIMAGE_HARDENING` | `ON` | Stack protector, stack clash and control-flow protection, checked standard library containers, `_FORTIFY_SOURCE` |

Missing optional libraries only remove the feature they provide; the configure
output says which were found.

## Running a development copy

Only one overlay runs per session, and the overlay reads the user's real
settings. A development copy should use both of these options so that it
neither collides with an installed overlay nor touches its settings:

    build/droxid-afterimage --instance dev --config /tmp/overlay-dev.conf

Useful options:

| Option | Meaning |
|---|---|
| `--source mock [--mock-participants N]` | A fake, animated call instead of Discord |
| `--backend layer-shell\|x11\|window` | Force an overlay technique (`window` is an ordinary window) |
| `--settings` | Open the settings window at start |
| `--edit` | Start in move-and-resize mode |
| `--self-test` | Show a generated video that travels through Discord and back |
| `--verbose` | Log the agent's capture statistics and details |
| `--debug-port PORT` | Use this DevTools port instead of detecting an installation |

Logging: Qt writes to the journal when stderr is not a terminal. Set
`QT_FORCE_STDERR_LOGGING=1` to capture output in a file or pipe. Categories are
`afterimage.app`, `afterimage.overlay`, `afterimage.discord`, `afterimage.agent` and `afterimage.devtools`
(enable debug output with `QT_LOGGING_RULES="afterimage.*.debug=true"`).

## Tests

    ctest --test-dir build --output-on-failure

The automated tests need no display server (they run on Qt's `offscreen`
platform) and redirect the config directory into the build tree.

| Test | Covers |
|---|---|
| `tst_tilemodel` | Tiles derived from a call; row operations, checked with `QAbstractItemModelTester` |
| `tst_settings` | Defaults, persistence, clamping of values from code and from the file, reset |
| `tst_editmode` | The real overlay scene driven with simulated mouse and keyboard: drag, clamp, resize, Done, Esc |
| `tst_agentserver` | Authentication (token, origin), frame parsing, malformed input, replacement of an agent |
| `tst_framedecodepipeline` | Ordering, frame dropping, live-stream gating, codec pinning, size limit |
| `tst_discordinstallation` | Flags file editing, announced port parsing |
| `tst_autostart` | Desktop entry creation and `Exec` quoting |
| `tst_remotecontrol` | Commands over the session bus, single instance (skipped without a session bus) |

What the automated tests cannot cover is the behaviour of a real compositor
and of the real Discord client. For the first there are manual programs:

    build/overlay-window-test --backend layer-shell --scenario resize
    build/fullscreen-window-test        # something fullscreen to test stacking against

`overlay-window-test` takes `--backend`, `--corner tl|tr|bl|br`, `--margin x,y`
and `--scenario static|resize|interactive|placement`, and prints geometry
changes and received mouse events.

Checking window behaviour without clicking: run with `WAYLAND_DEBUG=1` and look
for `zwlr_layer_shell_v1.get_layer_surface` (layer 3 is `overlay`),
`set_anchor`, `set_margin`, `set_size`, `set_keyboard_interactivity` and
`wl_surface.set_input_region`. A region object without any `add` is empty
(click-through); `nil` means the whole surface accepts input.

## Testing against Discord without your own session

A second, logged-out Discord can run next to the one you use, with its own
profile and DevTools port. With the Flatpak:

    P=~/.var/app/com.discordapp.Discord/cache/overlay-test
    flatpak run --env=DISCORD_USER_DATA_DIR="$P" com.discordapp.Discord \
        --multi-instance --remote-debugging-port=0
    build/droxid-afterimage --instance dev --config /tmp/overlay-dev.conf \
        --debug-port "$(head -1 "$P/discord/DevToolsActivePort")" --self-test --verbose

The login page has no data stores, so this tests injection and the transport
(`--self-test`), not the reading of a call. That needs a logged-in client.

For looking around inside the client, any DevTools frontend can attach to the
port (`chrome://inspect` in a Chromium browser, "Configure…" →
`127.0.0.1:<port>`).

## Conventions

- C++23, Qt idioms. `QT_NO_KEYWORDS` (write `Q_SIGNALS`, `Q_SLOTS`, `Q_EMIT`)
  and `QT_NO_CAST_FROM_ASCII` (use `u"…"_s` / `"…"_L1` literals) are enforced
  by the build. `-Wall -Wextra -Wpedantic` must stay clean.
- Ownership is expressed in types: `std::unique_ptr` / `std::shared_ptr` for
  owned objects, `QPointer` for observed `QObject`s that may go away. No
  `new`/`delete` pairs, no C-style casts or C string functions. Where a C API
  cannot be avoided (libwayland, POSIX signals) it is wrapped in one small
  class.
- Everything from outside the process is untrusted: the config file, files in
  Discord's profile, replies of the DevTools endpoint, and everything the agent
  sends, since other call participants control parts of it. Validate at the
  boundary, bound sizes and counts, and render outside text as plain text
  (`textFormat: Text.PlainText`).
- Comments say why, not what, and describe the code as it is rather than how
  it came to be. Public classes and non-obvious functions have a doc comment.
- Every source file starts with `SPDX-License-Identifier: GPL-3.0-or-later`.
- One topic per commit, with a message that explains the reason.

## Static analysis

A `compile_commands.json` is written into the build directory. A check set
that has proved useful:

    clang-tidy -p build -checks='-*,bugprone-*,cert-*,clang-analyzer-*,cppcoreguidelines-owning-memory,cppcoreguidelines-pro-type-cstyle-cast,cppcoreguidelines-pro-type-reinterpret-cast,cppcoreguidelines-pro-bounds-pointer-arithmetic' src/**/*.cpp
