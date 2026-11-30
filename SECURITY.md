# Security

## What using Droxid Afterimage means for your security

Droxid Afterimage gets the video of a call out of the Discord desktop client
running on the same computer. That needs two things you should know about
before using it.

**1. Discord is started with a debugging port.** The one-time setup adds
`--remote-debugging-port=0` to the flags Discord is started with. While
Discord runs, it then accepts Chromium DevTools connections on a random port on
`127.0.0.1`. A DevTools connection has full control over the client: it can
read your messages and your account token and act as you.

- The port is reachable from this computer only, not from the network.
- A web page in your browser cannot use it: browsers send an `Origin` header,
  which Chromium's DevTools endpoint rejects.
- **Any program and any user account on this computer can use it**, and so can
  sandboxed applications that share the network (most Flatpaks). The random
  port number is not a protection; it is written to a file in Discord's profile
  and can be found by scanning.

If you run software you do not trust on the same machine, or share the machine
with people you do not trust, do not use the setup. It can be removed at any
time on the *Discord* page of the settings window (or with `droxid-afterimage
--remove-setup`), followed by a restart of Discord.

**2. A script runs inside Discord.** The overlay evaluates
[`agent.js`](src/discord/injected/agent.js) in Discord's main window. That is a
modification of the client, which Discord's terms of service do not allow, in
the same way as every client mod. The script only reads (who is in the call,
their video) and sends what it reads to the overlay on `127.0.0.1`. It
changes two behaviours of Discord while it captures: it keeps incoming video
enabled when Discord's window is hidden, and it undoes Discord's automatic
"hide video while a game is in front". Both are restored when the overlay
stops. Nothing is written to Discord's installation.

## How the overlay protects itself

Other people in your call control some of the data the overlay processes
(their names, avatars and video). The overlay treats everything coming from
Discord as untrusted:

- The WebSocket the agent connects to listens on `127.0.0.1` only and requires
  a 256-bit random token that is generated at every start and given only to the
  injected script, plus a Discord `Origin`.
- Before injecting, the overlay checks that the DevTools endpoint identifies
  itself as Discord and that the page's debugger address is that same local
  port; redirects are not followed. The script, which contains the token, is
  therefore not sent anywhere else.
- Names and status text are rendered as plain text, never as HTML.
- Avatars are loaded only over HTTPS from Discord's own domains.
- Video frames are decoded only as the image format they declare, up to
  4096×4096 pixels, and only for streams that belong to the current call.
  Message sizes, participant and stream counts and text lengths are capped.
- The D-Bus interface offers four harmless actions (toggle edit mode, toggle
  visibility, open settings, quit).

A limit you should be aware of: the overlay cannot *prove* that the program
answering on Discord's announced port is Discord. A malicious program already
running under your account could take over a stale port and feed the overlay
fake tiles. Such a program could do far worse directly, which is why this is
accepted.

## Reporting a vulnerability

Please do not open a public issue for a security problem. Use GitHub's private
reporting instead: **Security → Report a vulnerability** on
<https://github.com/maxboeer/droxid-afterimage>. Describe what you found,
how to reproduce it and what an attacker gains. You will get an answer as soon
as the report has been read; there is no bounty.

Only the latest release is supported with fixes.
