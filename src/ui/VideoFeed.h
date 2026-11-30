// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QPointer>
#include <QSize>
#include <QString>
#include <QTimer>
#include <QVideoFrame>
#include <QVideoSink>
#include <QtQml/qqmlregistration.h>

namespace afterimage {

/// QML glue between a stream and a VideoOutput:
///
///     VideoOutput { id: output }
///     VideoFeed { streamKey: model.streamKey; videoSink: output.videoSink }
///
/// The feed subscribes to the FrameRouter for its stream key and pushes every
/// frame into the sink. `live` tells the scene whether pictures are actually
/// arriving, so a tile can fall back to the avatar when a stream stalls.
class VideoFeed : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString streamKey READ streamKey WRITE setStreamKey NOTIFY streamKeyChanged FINAL)
    Q_PROPERTY(QVideoSink *videoSink READ videoSink WRITE setVideoSink NOTIFY videoSinkChanged FINAL)
    Q_PROPERTY(bool live READ isLive NOTIFY liveChanged FINAL)
    Q_PROPERTY(QSize frameSize READ frameSize NOTIFY frameSizeChanged FINAL)
public:
    explicit VideoFeed(QObject *parent = nullptr);
    ~VideoFeed() override;

    QString streamKey() const { return m_streamKey; }
    void setStreamKey(const QString &key);

    QVideoSink *videoSink() const { return m_sink; }
    void setVideoSink(QVideoSink *sink);

    /// True while frames keep arriving (at least one within the last 2 s).
    bool isLive() const { return m_live; }
    QSize frameSize() const { return m_frameSize; }

    /// Called by the FrameRouter for each frame of this feed's stream.
    void present(const QVideoFrame &frame);

Q_SIGNALS:
    void streamKeyChanged();
    void videoSinkChanged();
    void liveChanged();
    void frameSizeChanged();

private:
    void setLive(bool live);

    QString m_streamKey;
    QPointer<QVideoSink> m_sink;
    QTimer m_stallTimer;
    QSize m_frameSize;
    bool m_live = false;
};

} // namespace afterimage
