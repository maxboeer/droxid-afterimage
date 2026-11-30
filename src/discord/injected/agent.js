// SPDX-License-Identifier: GPL-3.0-or-later
// Droxid Afterimage agent.
//
// This script is evaluated inside the Discord desktop client's main window by
// InjectedDiscordSource (through the Chrome DevTools Protocol). It reads who is
// in the current voice call from Discord's own stores, takes the participants'
// video streams, scales them down and sends them as JPEG frames to the overlay
// over a WebSocket on 127.0.0.1.
//
// Everything here depends on Discord internals that have no stability
// guarantee. The rules that keep it maintainable:
//   * Internals are located by stable strings and object shape, never by
//     minified names.
//   * Every access to an internal is guarded; a missing piece degrades one
//     feature and is logged, it never throws into Discord's own code.
//   * dispose() undoes everything the agent did to the page.
//
// The wire protocol is documented next to its C++ counterpart in AgentServer.h.
(() => {
    'use strict';

    // Replaced by the overlay before injection: { port, token }.
    const CONFIG = /*__AFTERIMAGE_CONFIG__*/{};

    const GLOBAL = '__droxidAfterimageAgent';
    const TAG = '[droxid-afterimage]';
    const PROTOCOL = 1;
    const CODEC_JPEG = 1;

    // The script is also installed to run on every new document, which
    // includes iframes (activities, embeds) and pop-out windows.
    if (window.top !== window || window.opener)
        return 'skipped: not the main window';
    if (!/(^|\.)discord(app)?\.com$/.test(location.hostname))
        return 'skipped: not a Discord page';

    try {
        window[GLOBAL]?.dispose('replaced by a newer agent');
    } catch { /* an older, broken agent must not stop this one */ }

    // ---------------------------------------------------------------- logging

    let sendToOverlay = null; // set once the socket is open

    function log(level, ...parts) {
        const text = parts.map(p => (p instanceof Error ? `${p.name}: ${p.message}` : typeof p === 'string' ? p : safeJson(p))).join(' ');
        (console[level] ?? console.log).call(console, TAG, text);
        sendToOverlay?.({ t: 'log', level, msg: text });
    }

    function safeJson(value) {
        try { return JSON.stringify(value); } catch { return String(value); }
    }

    // ------------------------------------------------------ Discord internals

    const REQUIRED_STORES = ['SelectedChannelStore', 'ChannelStore', 'VoiceStateStore', 'UserStore', 'SpeakingStore', 'VideoStreamStore'];
    const CHANGE_EVENTS = [
        'SPEAKING', 'VOICE_STATE_UPDATES', 'VOICE_CHANNEL_SELECT', 'RTC_CONNECTION_VIDEO', 'RTC_CONNECTION_STATE',
        'STREAM_CREATE', 'STREAM_UPDATE', 'STREAM_DELETE', 'STREAM_CLOSE', 'GUILD_MEMBER_UPDATE', 'USER_UPDATE',
    ];

    const discord = {
        stores: null,       // name -> Flux store
        dispatcher: null,
        leaseStream: null,  // (streamId) -> { stream: MediaStream, release() }
        visibilityManager: null,
        searchedOptional: false,
    };

    // The id under which the probe "chunk" below is announced. One fixed id
    // leaves a single entry in webpack's table however often we look.
    const PROBE_CHUNK = Symbol('droxid-afterimage');

    function webpackRequire() {
        const chunks = window.webpackChunkdiscord_app;
        if (!chunks || chunks.push === Array.prototype.push)
            return null; // the webpack runtime has not taken over the array yet
        // Several webpack runtimes (polyfills, error reporting, the app) hook
        // the same chunk array, and each one calls the callback with its own
        // require. The application's is the one with by far the most modules.
        const requires = [];
        try {
            chunks.push([[PROBE_CHUNK], {}, r => { requires.push(r); }]);
            chunks.pop();
        } catch { /* fall through */ }
        let best = null;
        let bestSize = 0;
        for (const require of requires) {
            const size = require?.c ? Object.keys(require.c).length : 0;
            if (size > bestSize) {
                best = require;
                bestSize = size;
            }
        }
        return best;
    }

    // True for instances of a class. Besides being the shape we look for, this
    // keeps the searches below away from Discord's message catalogues: those
    // are proxies that claim to have every property and create an entry for
    // each one that is read.
    function isClassInstance(value) {
        if (typeof value !== 'object' || value === null)
            return false;
        const prototype = Object.getPrototypeOf(value);
        return prototype !== null && prototype !== Object.prototype;
    }

    // Calls visit(value) for every loaded module's export object and each of
    // its members, until visit returns true.
    function eachExport(require, visit) {
        for (const id in require.c) {
            let exports;
            try { exports = require.c[id].exports; } catch { continue; }
            if (exports == null || exports === window)
                continue;
            const kind = typeof exports;
            if (kind !== 'object' && kind !== 'function')
                continue;
            try {
                if (visit(exports))
                    return;
                for (const key of Object.keys(exports)) {
                    let member;
                    try { member = exports[key]; } catch { continue; }
                    if (member != null && member !== window && visit(member))
                        return;
                }
            } catch { /* exotic export object; skip it */ }
        }
    }

    // Every Flux store derives from one base class that keeps a registry of
    // all instances, so finding any single store yields all of them by name.
    function locateStores(require) {
        let all = null;
        let dispatcher = null;
        eachExport(require, value => {
            if (!isClassInstance(value) || typeof value.getName !== 'function' || !value._dispatcher
                || typeof value.constructor?.getAll !== 'function')
                return false;
            all = value.constructor.getAll();
            dispatcher = value._dispatcher;
            return true;
        });
        if (!all)
            return false;

        const stores = {};
        for (const store of all) {
            try { stores[store.getName()] = store; } catch { /* unnamed store */ }
        }
        if (REQUIRED_STORES.some(name => !stores[name]))
            return false; // registry found, but the app has not finished loading
        discord.stores = stores;
        discord.dispatcher = dispatcher;
        return true;
    }

    // Optional internals: the overlay still shows the call without them, with
    // reduced video functionality.
    function locateOptionalInternals(require) {
        const source = fn => { try { return Function.prototype.toString.call(fn); } catch { return ''; } };

        eachExport(require, value => {
            // Discord's ref-counted registry of native video streams. Leasing
            // through it (instead of calling the voice engine directly) keeps
            // our use counted together with Discord's own video tiles, so
            // neither side tears the stream down under the other.
            if (!discord.leaseStream && typeof value === 'function') {
                const text = source(value);
                if (text.length < 2000 && text.includes('addDirectVideoOutputSink') && text.includes('removeDirectVideoOutputSink'))
                    discord.leaseStream = value;
            }
            // The singleton that turns all incoming video off after the
            // Discord window has been hidden for a while.
            if (!discord.visibilityManager && isClassInstance(value)
                && Object.hasOwn(value, 'HIDDEN_WINDOW_DISABLE_VIDEO_DURATION_MS')
                && typeof value.setIncomingVideoEnabled === 'function'
                && typeof value.incomingVideoEnabled === 'boolean')
                discord.visibilityManager = value;
            return Boolean(discord.leaseStream && discord.visibilityManager);
        });
        discord.searchedOptional = true;

        if (!discord.leaseStream)
            log('warn', 'video stream registry not found; video is only available for tiles Discord itself is showing');
        if (!discord.visibilityManager)
            log('warn', 'window visibility manager not found; video may stop while the Discord window is hidden');
    }

    function locateInternals() {
        const require = webpackRequire();
        if (!require || !locateStores(require))
            return false;
        locateOptionalInternals(require);
        return true;
    }

    // ------------------------------------------------- keeping video flowing

    // Discord stops requesting video from the server when it believes nobody
    // can see it: (1) 30 s after its window was hidden, and (2) while a game
    // is in the foreground. Both are exactly when an overlay is in use, so
    // while the overlay is capturing, the agent holds incoming video enabled.
    const videoHold = { active: false, original: null, hadOwn: false, lastOverride: new Map() };

    function setVideoHold(active) {
        if (videoHold.active === active)
            return;
        videoHold.active = active;
        const manager = discord.visibilityManager;
        if (!manager)
            return;
        try {
            if (active) {
                videoHold.hadOwn = Object.hasOwn(manager, 'setIncomingVideoEnabled');
                videoHold.original = manager.setIncomingVideoEnabled;
                const original = videoHold.original;
                manager.setIncomingVideoEnabled = function () { return original.call(this, true); };
                manager.setIncomingVideoEnabled(true);
            } else {
                if (videoHold.hadOwn)
                    manager.setIncomingVideoEnabled = videoHold.original;
                else
                    delete manager.setIncomingVideoEnabled;
                videoHold.original = null;
                // Hand control back in the state Discord would be in by now:
                // its own timer for a hidden window was swallowed by the hold.
                if (manager.discordVisible === false)
                    manager.setIncomingVideoEnabled(false);
            }
        } catch (error) {
            log('warn', 'could not change the incoming-video hold:', error);
        }
    }

    // (2) arrives as a "disable this user's video" action that is neither
    // persisted (the user's own choice to hide someone's video is, and is left
    // alone) nor automatic (Discord's reaction to a bad connection, also left
    // alone). It is undone the same way Discord undoes it itself when its
    // window becomes visible again.
    function onLocalVideoDisabled(action) {
        if (!videoHold.active || action?.persist !== false || action.isAutomatic === true
            || action.videoToggleState !== 'DISABLED')
            return;
        const userId = String(action.userId ?? '');
        const now = Date.now();
        if (now - (videoHold.lastOverride.get(userId) ?? 0) < 5000)
            return; // never fight Discord in a loop
        videoHold.lastOverride.set(userId, now);
        // Dispatching from inside a dispatch is not allowed; do it right after.
        queueMicrotask(() => {
            try {
                discord.dispatcher.dispatch({ ...action, videoToggleState: 'MANUAL_ENABLED' });
                log('info', 'kept video enabled for user', userId, 'although Discord is in the background');
            } catch (error) {
                log('warn', 'could not re-enable video:', error);
            }
        });
    }

    // ------------------------------------------------------------ call state

    let options = { maxWidth: 480, maxHeight: 360, fps: 20, quality: 0.75, includeSelf: true, includeScreens: true,
                    keepVideoWhileHidden: true, verbose: false, selfTest: false };

    function avatarUrl(user, guildId) {
        try {
            const url = user.getAvatarURL?.(guildId, 128, false);
            if (typeof url === 'string' && url)
                return new URL(url, location.origin).href;
        } catch { /* fall back to the public CDN scheme */ }
        if (user.avatar)
            return `https://cdn.discordapp.com/avatars/${user.id}/${user.avatar}.png?size=128`;
        let index = 0;
        try { index = Number((BigInt(user.id) >> 22n) % 6n); } catch { /* keep 0 */ }
        return `https://cdn.discordapp.com/embed/avatars/${index}.png`;
    }

    function streamIdOf(userId, guildId, context) {
        try {
            const id = discord.stores.VideoStreamStore.getStreamId(userId, guildId, context);
            return id == null || id === '' ? null : String(id);
        } catch {
            return null;
        }
    }

    // Returns { call, wanted } where wanted maps stream key -> native stream id
    // for every stream that should be captured.
    function readCall() {
        const wanted = new Map();
        if (options.selfTest)
            return { call: selfTest.call(wanted), wanted };

        const s = discord.stores;
        const channelId = s.SelectedChannelStore.getVoiceChannelId();
        if (!channelId)
            return { call: { inCall: false }, wanted };

        const channel = s.ChannelStore.getChannel(channelId);
        const guildId = channel?.guild_id ?? channel?.getGuildId?.() ?? null;
        const selfId = s.UserStore.getCurrentUser()?.id ?? null;

        let states = s.VoiceStateStore.getVoiceStatesForChannel(channelId) ?? {};
        if (states instanceof Map)
            states = Object.fromEntries(states);

        const participants = [];
        for (const [userId, voice] of Object.entries(states)) {
            const user = s.UserStore.getUser(userId);
            if (!user)
                continue;
            const isSelf = userId === selfId;
            let nick = null;
            try { nick = guildId ? s.GuildMemberStore?.getNick(guildId, userId) : null; } catch { /* no nick */ }

            const streams = [];
            if (!isSelf || options.includeSelf) {
                const camera = streamIdOf(userId, guildId, 'default');
                if (camera) {
                    streams.push({ key: `c:${camera}`, kind: 'camera' });
                    wanted.set(`c:${camera}`, camera);
                }
                const screen = options.includeScreens ? streamIdOf(userId, guildId, 'stream') : null;
                if (screen) {
                    streams.push({ key: `s:${screen}`, kind: 'screen' });
                    wanted.set(`s:${screen}`, screen);
                }
            }

            let speaking = false;
            try { speaking = Boolean(s.SpeakingStore.isSpeaking(userId)); } catch { /* unknown */ }

            participants.push({
                id: userId,
                name: nick || user.globalName || user.username || userId,
                avatar: avatarUrl(user, guildId),
                self: isSelf,
                speaking,
                muted: Boolean(voice?.mute || voice?.selfMute || voice?.suppress),
                deafened: Boolean(voice?.deaf || voice?.selfDeaf),
                streams,
            });
        }
        participants.sort((a, b) => a.name.localeCompare(b.name) || a.id.localeCompare(b.id));

        return { call: { inCall: true, channelId, channelName: channel?.name ?? '', participants }, wanted };
    }

    // ------------------------------------------------------------- self test

    // A synthetic participant with a generated video, so the whole path from
    // this page to the overlay can be checked without being in a call.
    const selfTest = {
        canvas: null, stream: null, timer: 0, frame: 0,
        start() {
            if (this.stream)
                return;
            this.canvas = document.createElement('canvas');
            this.canvas.width = 640;
            this.canvas.height = 360;
            const context = this.canvas.getContext('2d');
            const draw = () => {
                const t = ++this.frame;
                context.fillStyle = `hsl(${t % 360} 60% 35%)`;
                context.fillRect(0, 0, 640, 360);
                context.fillStyle = '#fff';
                context.font = 'bold 40px sans-serif';
                context.fillText('Droxid Afterimage self-test', 40, 150);
                context.fillText(`frame ${t}`, 40, 210);
                context.fillRect((t * 6) % 640, 300, 60, 30);
            };
            draw();
            this.stream = this.canvas.captureStream(30);
            this.timer = setInterval(draw, 33);
        },
        stop() {
            clearInterval(this.timer);
            this.stream?.getTracks().forEach(track => track.stop());
            this.stream = this.canvas = null;
        },
        call(wanted) {
            this.start();
            wanted.set('c:selftest', 'selftest');
            return {
                inCall: true, channelId: 'selftest', channelName: 'Self-test',
                participants: [
                    { id: 'selftest', name: 'Self-test', avatar: '', self: false, speaking: Math.floor(Date.now() / 1000) % 2 === 0,
                      muted: false, deafened: false, streams: [{ key: 'c:selftest', kind: 'camera' }] },
                    { id: 'selftest-2', name: 'No camera', avatar: '', self: false, speaking: false,
                      muted: true, deafened: false, streams: [] },
                ],
            };
        },
    };

    // --------------------------------------------------------------- capture

    // All pixel work (reading frames, scaling, JPEG encoding, sending) happens
    // in a worker: it keeps Discord's UI thread free, and workers keep running
    // at full speed while the Discord window is hidden, when the page's own
    // timers and animation frames are throttled.
    function workerMain() {
        let socket = null;
        let config = { maxWidth: 480, maxHeight: 360, fps: 20, quality: 0.75 };
        const streams = new Map(); // key -> entry
        const encoder = new TextEncoder();
        const MAX_BUFFERED_BYTES = 4 << 20;

        function socketReady() {
            return socket && socket.readyState === WebSocket.OPEN;
        }

        async function encodeAndSend(frame, entry) {
            try {
                const scale = Math.min(1, config.maxWidth / frame.displayWidth, config.maxHeight / frame.displayHeight);
                const width = Math.max(2, Math.round(frame.displayWidth * scale));
                const height = Math.max(2, Math.round(frame.displayHeight * scale));
                if (!entry.canvas || entry.canvas.width !== width || entry.canvas.height !== height) {
                    entry.canvas = new OffscreenCanvas(width, height);
                    entry.context = entry.canvas.getContext('2d', { alpha: false, desynchronized: true });
                }
                entry.context.drawImage(frame, 0, 0, width, height);
                frame.close();
                frame = null;

                const blob = await entry.canvas.convertToBlob({ type: 'image/jpeg', quality: config.quality });
                const payload = new Uint8Array(await blob.arrayBuffer());
                if (!socketReady() || !streams.has(entry.key))
                    return;

                // Frame header, little endian: "DAIF", u8 version, u8 codec,
                // u16 key length, f64 capture time (ms), key, payload.
                const message = new Uint8Array(16 + entry.keyBytes.length + payload.length);
                const view = new DataView(message.buffer);
                message.set([0x44, 0x41, 0x49, 0x46], 0);
                view.setUint8(4, 1);
                view.setUint8(5, 1 /* JPEG */);
                view.setUint16(6, entry.keyBytes.length, true);
                view.setFloat64(8, Date.now(), true);
                message.set(entry.keyBytes, 16);
                message.set(payload, 16 + entry.keyBytes.length);
                socket.send(message);

                entry.sent++;
                entry.width = width;
                entry.height = height;
            } catch (error) {
                entry.errors++;
                entry.lastError = String(error);
            } finally {
                frame?.close();
                entry.busy = false;
            }
        }

        async function pump(entry) {
            try {
                for (;;) {
                    const { value: frame, done } = await entry.reader.read();
                    if (done)
                        break;
                    entry.received++;
                    const now = performance.now();
                    const interval = 1000 / config.fps;
                    // Frames must always be read and closed promptly, or the
                    // source stalls; frames we do not want are dropped here.
                    if (entry.busy || now < entry.nextDue || !socketReady() || socket.bufferedAmount > MAX_BUFFERED_BYTES) {
                        frame.close();
                        continue;
                    }
                    entry.nextDue = Math.max(entry.nextDue + interval, now - interval / 2);
                    entry.busy = true;
                    encodeAndSend(frame, entry);
                }
            } catch (error) {
                entry.lastError = String(error);
            }
            if (streams.get(entry.key) === entry) {
                streams.delete(entry.key);
                postMessage({ t: 'ended', key: entry.key, error: entry.lastError ?? null });
            }
        }

        setInterval(() => {
            if (!streams.size)
                return;
            const stats = {};
            for (const [key, e] of streams)
                stats[key] = { received: e.received, sent: e.sent, errors: e.errors, width: e.width, height: e.height, lastError: e.lastError ?? null };
            postMessage({ t: 'stats', streams: stats });
        }, 2000);

        onmessage = ({ data }) => {
            switch (data.t) {
            case 'connect':
                socket = new WebSocket(data.url);
                socket.binaryType = 'arraybuffer';
                socket.onopen = () => postMessage({ t: 'open' });
                socket.onclose = event => postMessage({ t: 'close', code: event.code });
                socket.onmessage = event => { if (typeof event.data === 'string') postMessage({ t: 'message', data: event.data }); };
                break;
            case 'send':
                if (socketReady())
                    socket.send(data.text);
                break;
            case 'config':
                config = data.config;
                break;
            case 'add': {
                const entry = { key: data.key, keyBytes: encoder.encode(data.key), reader: data.readable.getReader(),
                                busy: false, nextDue: 0, received: 0, sent: 0, errors: 0, width: 0, height: 0 };
                streams.set(data.key, entry);
                pump(entry);
                break;
            }
            case 'remove': {
                const entry = streams.get(data.key);
                streams.delete(data.key);
                entry?.reader.cancel().catch(() => {});
                break;
            }
            case 'shutdown':
                for (const entry of streams.values())
                    entry.reader.cancel().catch(() => {});
                streams.clear();
                socket?.close();
                break;
            }
        };
    }

    const captures = new Map(); // stream key -> { streamId, lease, track, startedAt, lastReceived, lastProgressAt }
    const failedUntil = new Map(); // stream key -> time before which capture is not retried
    let worker = null;

    function openStream(streamId) {
        if (options.selfTest && streamId === 'selftest')
            return { stream: selfTest.stream, release() {} };
        if (discord.leaseStream) {
            const lease = discord.leaseStream(streamId);
            if (lease?.stream instanceof MediaStream && typeof lease.release === 'function')
                return lease;
            try { lease?.release?.(); } catch { /* not a lease after all */ }
            throw new Error('the stream registry returned an unexpected value');
        }
        // Without the registry we must not register a native sink ourselves
        // (Discord would remove it under us). Attaching to the stream works
        // for as long as Discord itself is displaying it.
        if (typeof window.createDiscordStream !== 'function')
            throw new Error('this client has no native video stream support');
        const stream = window.createDiscordStream(streamId);
        return { stream, release() { stream.getTracks().forEach(track => track.stop()); } };
    }

    function startCapture(key, streamId) {
        let lease = null;
        try {
            lease = openStream(streamId);
            // Discord's tracks must stay untouched; work on a clone.
            const source = lease.stream.getVideoTracks()[0];
            if (!source)
                throw new Error('the stream has no video track');
            const track = source.clone();
            const processor = new MediaStreamTrackProcessor({ track, maxBufferSize: 2 });
            worker.postMessage({ t: 'add', key, readable: processor.readable }, [processor.readable]);
            captures.set(key, { streamId, lease, track, startedAt: Date.now(), lastReceived: 0, lastProgressAt: Date.now() });
            if (options.verbose)
                log('info', 'capturing', key);
        } catch (error) {
            try { lease?.release(); } catch { /* nothing to release */ }
            failedUntil.set(key, Date.now() + 5000);
            log('warn', 'could not capture', key, '-', error);
        }
    }

    function stopCapture(key, retryDelayMs = 0) {
        const capture = captures.get(key);
        if (!capture)
            return;
        captures.delete(key);
        worker?.postMessage({ t: 'remove', key });
        try { capture.track.stop(); } catch { /* already stopped */ }
        try { capture.lease.release(); } catch (error) { log('warn', 'releasing', key, 'failed:', error); }
        if (retryDelayMs > 0)
            failedUntil.set(key, Date.now() + retryDelayMs);
    }

    function reconcileCaptures(wanted) {
        for (const key of [...captures.keys()]) {
            if (!wanted.has(key))
                stopCapture(key);
        }
        const now = Date.now();
        for (const [key, streamId] of wanted) {
            if (!captures.has(key) && now >= (failedUntil.get(key) ?? 0))
                startCapture(key, streamId);
        }
        for (const key of [...failedUntil.keys()]) {
            if (!wanted.has(key))
                failedUntil.delete(key);
        }
        if (options.keepVideoWhileHidden)
            setVideoHold(captures.size > 0);
    }

    function onWorkerStats(stats) {
        const now = Date.now();
        for (const [key, capture] of captures) {
            const received = stats[key]?.received ?? 0;
            if (received !== capture.lastReceived) {
                capture.lastReceived = received;
                capture.lastProgressAt = now;
            } else if (now - capture.lastProgressAt > 8000) {
                // No frame for a while although the stream still exists:
                // take a fresh lease, the old one may have been torn down.
                log('warn', 'no frames for', key, '- restarting its capture');
                stopCapture(key, 2000);
            }
        }
        if (options.verbose)
            sendToOverlay?.({ t: 'stats', streams: stats });
    }

    // ------------------------------------------------------------- main loop

    let disposed = false;
    let configured = false;
    let ready = false;
    let lastCallJson = '';
    let refreshQueued = false;
    let pollTimer = 0;
    const subscriptions = [];

    function refresh() {
        refreshQueued = false;
        if (disposed || !configured)
            return;
        if (!ready && !options.selfTest)
            return;
        try {
            const { call, wanted } = readCall();
            reconcileCaptures(wanted);
            const json = JSON.stringify(call);
            if (json !== lastCallJson) {
                lastCallJson = json;
                sendToOverlay?.({ t: 'state', call });
            }
        } catch (error) {
            log('error', 'reading the call state failed:', error);
        }
    }

    // Coalesces bursts of store events into one refresh. A microtask (rather
    // than a timer) is used on purpose: timers of a hidden page are throttled
    // to once per second, which would make speaking indicators lag.
    function queueRefresh() {
        if (refreshQueued || disposed)
            return;
        refreshQueued = true;
        queueMicrotask(refresh);
    }

    function subscribe(type, handler) {
        const guarded = action => { try { handler(action); } catch (error) { log('error', type, 'handler failed:', error); } };
        try {
            discord.dispatcher.subscribe(type, guarded);
            subscriptions.push([type, guarded]);
        } catch (error) {
            log('warn', 'could not subscribe to', type, '-', error);
        }
    }

    function reportPhase() {
        let phase = 'loading';
        if (ready) {
            let loggedIn = false;
            try { loggedIn = Boolean(discord.stores.UserStore.getCurrentUser()); } catch { /* treat as logged out */ }
            phase = loggedIn ? 'ready' : 'logged-out';
        }
        sendToOverlay?.({ t: 'phase', phase });
    }

    function tryBecomeReady() {
        if (ready || disposed)
            return;
        let found = false;
        try { found = locateInternals(); } catch (error) { log('error', 'locating Discord internals failed:', error); }
        if (!found)
            return;
        ready = true;
        for (const type of CHANGE_EVENTS)
            subscribe(type, queueRefresh);
        subscribe('AUDIO_SET_LOCAL_VIDEO_DISABLED', onLocalVideoDisabled);
        subscribe('CONNECTION_OPEN', () => { reportPhase(); queueRefresh(); });
        subscribe('LOGOUT', () => { reportPhase(); queueRefresh(); });
        log('info', 'attached to Discord; stream registry:', Boolean(discord.leaseStream),
            'visibility manager:', Boolean(discord.visibilityManager));
        reportPhase();
        queueRefresh();
    }

    function onOverlayMessage(text) {
        let message;
        try { message = JSON.parse(text); } catch { return; }
        if (message.t === 'configure') {
            const wasHolding = options.keepVideoWhileHidden;
            options = { ...options, ...message.options };
            worker.postMessage({ t: 'config', config: { maxWidth: options.maxWidth, maxHeight: options.maxHeight,
                                                         fps: options.fps, quality: options.quality } });
            if (wasHolding && !options.keepVideoWhileHidden)
                setVideoHold(false);
            if (!options.selfTest)
                selfTest.stop();
            configured = true;
            lastCallJson = '';
            reportPhase();
            queueRefresh();
        }
    }

    function dispose(reason) {
        if (disposed)
            return;
        disposed = true;
        clearInterval(pollTimer);
        for (const [type, handler] of subscriptions) {
            try { discord.dispatcher.unsubscribe(type, handler); } catch { /* dispatcher gone */ }
        }
        for (const key of [...captures.keys()])
            stopCapture(key);
        setVideoHold(false);
        selfTest.stop();
        sendToOverlay = null;
        try { worker?.postMessage({ t: 'shutdown' }); } catch { /* worker gone */ }
        // Give the worker a moment to close the socket cleanly.
        const dying = worker;
        setTimeout(() => dying?.terminate(), 500);
        worker = null;
        if (window[GLOBAL] === api)
            delete window[GLOBAL];
        console.info(TAG, 'agent stopped:', reason);
    }

    const api = { protocol: PROTOCOL, dispose };
    window[GLOBAL] = api;

    try {
        const workerUrl = URL.createObjectURL(new Blob([`(${workerMain.toString()})()`], { type: 'text/javascript' }));
        worker = new Worker(workerUrl, { name: 'droxid-afterimage' });
        URL.revokeObjectURL(workerUrl);
    } catch (error) {
        delete window[GLOBAL];
        return `failed: could not start the worker: ${error}`;
    }

    worker.onerror = event => { console.error(TAG, 'worker error:', event.message); dispose('worker error'); };
    worker.onmessage = ({ data }) => {
        if (disposed)
            return;
        switch (data.t) {
        case 'open':
            sendToOverlay = message => worker?.postMessage({ t: 'send', text: JSON.stringify(message) });
            sendToOverlay({ t: 'hello', protocol: PROTOCOL, codec: CODEC_JPEG, href: location.origin + location.pathname,
                            releaseChannel: window.GLOBAL_ENV?.RELEASE_CHANNEL ?? null });
            break;
        case 'message':
            onOverlayMessage(data.data);
            break;
        case 'close':
            // The agent lives exactly as long as its overlay; a new overlay
            // injects a new agent.
            dispose(`overlay connection closed (${data.code})`);
            break;
        case 'stats':
            onWorkerStats(data.streams);
            break;
        case 'ended':
            if (captures.has(data.key)) {
                if (data.error)
                    log('warn', 'capture of', data.key, 'ended:', data.error);
                stopCapture(data.key, 2000);
                queueRefresh();
            }
            break;
        }
    };
    // Discord's CSP allows ws://127.0.0.1:* but not ws://localhost.
    worker.postMessage({ t: 'connect', url: `ws://127.0.0.1:${CONFIG.port}/agent?token=${encodeURIComponent(CONFIG.token)}` });

    // Discord may still be starting up (the script also runs at document
    // start after a reload), so keep looking until its stores exist. The same
    // timer is the safety net for store changes no subscribed event announced.
    pollTimer = setInterval(() => {
        tryBecomeReady();
        queueRefresh();
    }, 1000);
    tryBecomeReady();

    return 'injected';
})()
