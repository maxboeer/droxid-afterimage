// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>
#include <QVideoFrame>

namespace afterimage {

class VideoFeed;

/// Hands decoded frames to whichever on-screen tiles show their stream.
///
/// Sources push frames in with deliver(); VideoFeed objects created from QML
/// subscribe by stream key. The router remembers the most recent frame per
/// stream so a tile created later shows a picture immediately. Only frames of
/// the streams announced with setLiveStreams() are accepted, which bounds what
/// the router can be made to hold.
/// Lives on the GUI thread; all calls must be made there.
class FrameRouter : public QObject
{
    Q_OBJECT
public:
    explicit FrameRouter(QObject *parent = nullptr);
    ~FrameRouter() override;

    /// The router used by VideoFeed objects instantiated from QML.
    static FrameRouter *instance();

    void subscribe(const QString &streamKey, VideoFeed *feed);
    void unsubscribe(const QString &streamKey, VideoFeed *feed);

    /// Declares which streams exist. Frames of other streams are dropped,
    /// and cached frames of streams no longer listed are forgotten.
    void setLiveStreams(const QList<QString> &streamKeys);

public Q_SLOTS:
    void deliver(const QString &streamKey, const QVideoFrame &frame);

private:
    QMultiHash<QString, VideoFeed *> m_feeds;
    QHash<QString, QVideoFrame> m_lastFrames;
    QSet<QString> m_liveStreams;
};

} // namespace afterimage
