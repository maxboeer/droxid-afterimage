// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QList>
#include <QMetaType>
#include <QString>
#include <QUrl>

/// Plain value types describing a voice call. They are the only vocabulary
/// shared between a DiscordSource (which produces them) and the UI (which
/// renders them), so neither side needs to know about the other.
namespace afterimage {

enum class StreamKind {
    Camera, ///< A participant's webcam.
    Screen, ///< A "Go Live" screen or application share.
};

/// One live video stream of a participant.
struct VideoStream {
    /// Identifies the stream for as long as it lives. Frames delivered through
    /// DiscordSource::videoFrame() carry the same key. Opaque to the UI.
    QString key;
    StreamKind kind = StreamKind::Camera;

    bool operator==(const VideoStream &) const = default;
};

struct Participant {
    QString id; ///< Discord user id (snowflake).
    QString displayName;
    QUrl avatarUrl;
    bool isSelf = false;
    bool speaking = false;
    bool muted = false; ///< Self- or server-muted.
    bool deafened = false; ///< Self- or server-deafened.
    QList<VideoStream> streams;

    bool operator==(const Participant &) const = default;
};

/// Complete snapshot of the call the local user is in. A source always
/// publishes whole snapshots, never deltas, so a consumer can not get out of
/// sync; with at most a few dozen participants the cost is irrelevant.
struct CallState {
    bool inCall = false;
    QString channelId;
    QString channelName;
    QList<Participant> participants;

    bool operator==(const CallState &) const = default;
};

} // namespace afterimage

Q_DECLARE_METATYPE(afterimage::CallState)
