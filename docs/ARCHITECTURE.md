# Architecture

This document explains how Droxid Afterimage is put together: the parts, how
data flows between them, and where to add things. For building and testing see
[DEVELOPMENT.md](DEVELOPMENT.md); for packages see [PACKAGING.md](PACKAGING.md).

## The idea in one paragraph

Discord has no API that gives a third-party program the video of the other
people in a call. The desktop client itself has it, though, and the client is a
Chromium application. So the overlay attaches to the client's DevTools port,
evaluates a script (the *agent*) in Discord's main window, and the agent reads
the call from Discord's own data stores, scales each video down to tile size
and sends it to the overlay over a WebSocket on `127.0.0.1`. The overlay
decodes the frames and draws them in a transparent, click-through window that
the compositor keeps above everything else.

```
 Discord client (Chromium)                    droxid-afterimage
┌───────────────────────────┐   DevTools    ┌──────────────────────────────┐
│ main window               │◄──(inject)────│ InjectedDiscordSource        │
│  ┌─────────────────────┐  │               │  DevToolsClient              │
│  │ agent.js            │  │  WebSocket    │  AgentServer ──► FrameDecode │
│  │  call state (JSON) ─┼──┼──127.0.0.1───►│                   Pipeline   │
│  │  worker: JPEG frames┼──┼──────────────►│        │              │      │
│  └─────────────────────┘  │               │   CallState      QVideoFrame │
└───────────────────────────┘               │        ▼              ▼      │
                                            │   TileModel      FrameRouter │
                                            │        └──► QML scene ◄──┘   │
                                            │         in an OverlayWindow  │
                                            └──────────────────────────────┘
```

## Source layout

| Directory | Contents |
|---|---|
| `src/core/` | `CallState` (the value types describing a call) and `appinfo` (application ID, Flatpak detection) |
| `src/discord/` | `DiscordSource`, the abstract connection to Discord, and `MockDiscordSource` |
| `src/discord/injected/` | The real source: `InjectedDiscordSource`, `DevToolsClient`, `AgentServer`, `DiscordInstallation`, and `agent.js` |
| `src/video/` | `FrameDecoder` (abstract) with `ImageFrameDecoder`, `FrameDecodePipeline`, `FrameRouter` |
| `src/overlay/` | `OverlayWindow` (abstract) and one subclass per windowing technique; `OverlayWindowFactory`; `WaylandGlobals` |
| `src/shortcuts/` | `GlobalShortcuts` (abstract) and `KdeGlobalShortcuts` |
| `src/settings/` | `Settings`, the `SettingsGroup` base class and the five groups |
| `src/ui/` | `TileModel`, `VideoFeed`, `SettingsWindow`; QML for the overlay scene (`qml/`) and the settings window (`qml/settings/`) |
| `src/app/` | `Application` (composition root), `OverlayController` and `AppController` (what QML talks to), `RemoteControl`, `Autostart`, `SetupCommand`, `UnixSignals` |

Everything except `main()` is compiled into the static library `afterimage`, so tests
link the real code including the QML module `DroxidAfterimage`.

## The abstractions and their implementations

The program is built around four abstract base classes. Each hides one thing
that differs between environments, and each new environment is a new subclass
plus one line in a factory.

### `DiscordSource`: where call data comes from

Publishes complete `CallState` snapshots (never deltas, so a consumer cannot
get out of step) and decoded `QVideoFrame`s tagged with a stream key.

- `InjectedDiscordSource`: the real thing, described below.
- `MockDiscordSource`: an animated fake call for development and for trying
  the overlay without Discord (`--source mock`).

### `OverlayWindow`: how a window stays on top and click-through

The base class hosts the QML scene, keeps the window exactly as large as the
scene's root item, unmaps it while the scene is empty, and tracks placement
(screen corner plus distance) and interactivity. Subclasses supply what the
windowing system needs. There is one subclass per *technique*, not per desktop,
because several desktops share a technique:

- `LayerShellOverlayWindow`: the `overlay` layer of wlr-layer-shell, through
  LayerShellQt. Used on KDE Plasma, Sway, Hyprland, niri, COSMIC, Wayfire,
  labwc, river.
- `X11OverlayWindow`: an override-redirect window. Used in X11 sessions and,
  through XWayland, on Wayland compositors without layer-shell (GNOME).
- `PlainOverlayWindow`: an ordinary window, for development.

`OverlayWindowFactory` chooses before `QGuiApplication` exists, because the
choice decides which Qt platform plugin is loaded. It asks the compositor
whether it advertises `zwlr_layer_shell_v1` with a short-lived connection of
its own (`WaylandGlobals`), since Qt offers no way to ask.

Two details that are easy to get wrong:

- Click-through is `Qt::WindowTransparentForInput`, which both platform plugins
  turn into an empty input region. Hiding and showing a window creates a new
  native surface that accepts input again, so the base class re-applies the
  region after every `show()`.
- In edit mode ("interactive") the window ignores the placement and sits at the
  screen's origin, and the scene makes itself as large as the screen, so tiles
  can be dragged anywhere.

### `GlobalShortcuts`: keys that work while a game has the focus

A Wayland client cannot grab keys; it has to ask the desktop.
`KdeGlobalShortcuts` does that through KGlobalAccel. Where there is no backend,
the same actions are reachable through `RemoteControl` (see below), so users
bind `droxid-afterimage --toggle-edit` in their desktop's own shortcut settings.

### `DiscordInstallation`: where a packaging keeps Discord's files

The source needs the client's profile directory (Chromium writes the DevTools
port it listens on into `DevToolsActivePort` there) and the launcher's flags
file (to make Discord open that port at all). `FlatpakDiscordInstallation` and
`NativeDiscordInstallation` know the paths.

### Smaller ones

- `FrameDecoder`: one stream's compressed frames to `QVideoFrame`s.
  `ImageFrameDecoder` handles JPEG and WebP; a stateful video codec would be
  another subclass.
- `SettingsGroup`: see "Settings" below.

## How the injected source works

`InjectedDiscordSource` is a small state machine driven by a 2-second timer, so
the overlay and Discord can be started, stopped and reloaded in any order:

1. For every detected installation, read `DevToolsActivePort`. Ask
   `http://127.0.0.1:<port>/json/version` and `/json/list`. Only continue if the
   endpoint identifies itself as Discord, has a page on `discord.com` that is
   not a pop-out, and that page's debugger address is the same port on
   loopback.
2. Attach to the page (`DevToolsClient`), register `agent.js` to run on every
   new document (so a reload of Discord re-injects it), and evaluate it now.
   The script is given the port and the token of `AgentServer`.
3. The agent connects to `AgentServer`. From then on call snapshots arrive as
   JSON and frames as binary messages; `FrameDecodePipeline` decodes them on a
   small thread pool and the source emits `videoFrame`.
4. If the agent's socket closes, the call is cleared; if the DevTools
   connection closes, the source goes back to step 1.

The protocol between agent and overlay is documented at the top of
[`src/discord/injected/AgentServer.h`](../src/discord/injected/AgentServer.h).

### What the agent does inside Discord

[`agent.js`](../src/discord/injected/agent.js) depends on Discord internals
that have no stability guarantee. It follows three rules: locate internals by
stable strings and object shape, never by minified names; guard every access,
so a missing piece degrades one feature and is logged; undo everything in
`dispose()`. What it relies on, as found in the client (stable 1.0.170, late
2026):

- **Module access.** `window.webpackChunkdiscord_app` is hooked by several
  webpack runtimes (polyfills, error reporting, the application). Pushing a
  probe chunk calls back once per runtime; the application's `require` is the
  one with by far the largest module cache.
- **Stores.** Every Flux store derives from a base class with a static
  `getAll()` and has `getName()`. Finding one store yields all of them by name.
  The agent uses `SelectedChannelStore`, `ChannelStore`, `VoiceStateStore`,
  `UserStore`, `GuildMemberStore`, `SpeakingStore` and `VideoStreamStore`, and
  the dispatcher (`store._dispatcher`) for change events.
- **Proxies.** Discord's message catalogues are proxies that claim to have
  every property and create an entry for each one read. The agent only
  inspects class instances for that reason.
- **Video streams.** In the desktop client, video is decoded by a native
  module and reaches the page as a `MediaStream` from
  `window.createDiscordStream(streamId)`, after
  `addDirectVideoOutputSink(streamId)` on the voice engine. Discord wraps both
  in a small ref-counted registry. The agent finds the registry's lease
  function by its source text and takes leases through it, so its use is
  counted together with Discord's own tiles and neither side tears the stream
  down under the other.
- **Capture.** A leased track is cloned and read with
  `MediaStreamTrackProcessor` in a blob worker, which scales frames to tile
  size, encodes JPEG and sends them. Workers keep running at full speed while
  Discord's window is hidden; the page's own timers do not.
- **Keeping video flowing.** Discord stops requesting video from the server
  when it believes nobody can see it: 30 seconds after its window was hidden (a
  singleton with the property `HIDDEN_WINDOW_DISABLE_VIDEO_DURATION_MS`), and
  per user while a game is visible (a non-persisted
  `AUDIO_SET_LOCAL_VIDEO_DISABLED` action). While capturing, the agent holds
  the first and undoes the second, and restores Discord's state when it stops.
  A user's own lease also marks the stream as "has an active sink", which is
  what keeps a participant from being dropped as off-screen.
- **Content security policy.** `connect-src` allows `ws://127.0.0.1:*` (not
  `localhost`) and blob workers are allowed, which is what the transport uses.

### When a Discord update breaks it

Run with `--verbose`. The log line `attached to Discord; stream registry: …
visibility manager: …` says which internals were found. If the agent never gets
past "Discord is starting", the stores were not found: check the module access
and the store base class first. `--self-test` exercises the whole transport
with a generated video and no Discord internals at all, which separates "the
pipeline is broken" from "Discord changed".

## Data flow on the overlay side

- `Application` receives each `CallState`, applies the participant settings
  (hide yourself, hide screen shares) and hands the result to `TileModel`.
- `TileModel` derives the tiles (one per participant, one more per screen
  share) and applies changes as row insertions, removals, moves and data
  changes. Delegates and their video sinks therefore survive updates.
- Frames go `AgentServer` → `FrameDecodePipeline` (pool threads) →
  `FrameRouter` (GUI thread) → the `VideoFeed` of the tile showing that stream
  → the `QVideoSink` of a QML `VideoOutput`.

Bounds worth knowing: frames are only accepted for streams of the current call
snapshot; each stream holds at most one frame waiting to be decoded and one
waiting to be displayed (a late frame of a live picture is worth nothing);
participant count, stream count, key and name lengths, message sizes and image
dimensions are capped.

## Threads

Everything lives on the GUI thread except decoding, which runs on
`FrameDecodePipeline`'s pool. A stream is decoded by one task at a time; the
hand-over state is protected by a per-stream mutex. Qt Quick's render thread is
only touched through `QVideoSink::setVideoFrame`, which is thread-safe.

## Settings

`Settings` owns five `SettingsGroup`s (layout, appearance, participants, video,
shortcuts) and is exposed to QML as a singleton. A group only declares
`Q_PROPERTY`s with validating setters that share one `changed()` signal.
`SettingsGroup` implements loading, saving, defaults and reset for all of them
through the meta-object system. Changes apply immediately (whoever depends on a
group listens to `changed()`) and are written to the config file after a short
delay.

To add a setting: add the property, getter and clamping setter to the group,
use it where it takes effect, and add a row to the matching page in
`src/ui/qml/settings/`.

## What QML sees

Three singletons, all owned by `Application` and handed to the QML engine
through a `create()` factory:

- `Settings`: how things look and behave (persistent).
- `Overlay` (`OverlayController`): the tiles, edit mode, status text (runtime
  state of the overlay).
- `App` (`AppController`): screens, connection state, Discord setup,
  autostart, shortcut helpers.

The overlay scene (`Main.qml`) deliberately uses no Qt Quick Controls; the
settings window does.

## Running instance and remote commands

`RemoteControl` registers the application ID as a D-Bus name on the session
bus. That makes the overlay single-instance and lets `droxid-afterimage
--toggle-edit`, `--toggle`, `--settings` and `--quit` reach the running one.

## Extending

| To support … | add … |
|---|---|
| another desktop's overlay technique | an `OverlayWindow` subclass and a case in `OverlayWindowFactory` |
| another desktop's global shortcuts | a `GlobalShortcuts` subclass and a case in `GlobalShortcuts::create()` |
| another way Discord is packaged | a `DiscordInstallation` subclass and an entry in `DiscordInstallation::detect()` |
| another way to reach Discord | a `DiscordSource` subclass and a case in `Application::createSource()` |
| another video codec | a `FrameDecoder` subclass, a `FrameCodec` value, and the encoder in `agent.js` |
