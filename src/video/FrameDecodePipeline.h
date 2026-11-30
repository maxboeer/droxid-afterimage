// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "video/EncodedFrame.h"

#include <QHash>
#include <QObject>
#include <QThreadPool>
#include <QVideoFrame>

#include <memory>

namespace afterimage {

/// Decodes the frames of many streams off the GUI thread.
///
/// Streams are decoded in parallel, but each stream strictly in order by its
/// own decoder. If frames of a stream arrive faster than they can be decoded
/// or displayed, only the newest is kept: for a live picture a late frame is
/// worth nothing. Memory use is therefore bounded by the number of streams,
/// which the owner declares with setLiveStreams(); frames of other streams
/// are not accepted.
class FrameDecodePipeline : public QObject
{
    Q_OBJECT
public:
    explicit FrameDecodePipeline(QObject *parent = nullptr);
    ~FrameDecodePipeline() override;

    /// Declares which streams exist. Decoders of streams no longer listed are
    /// dropped, and nothing of theirs is delivered anymore.
    void setLiveStreams(const QList<QString> &streamKeys);

    /// Queues a frame of a live stream; returns immediately. Frames of other
    /// streams are ignored. Call from the object's thread.
    void submit(const EncodedFrame &frame);

Q_SIGNALS:
    /// Emitted in the object's thread.
    void frameDecoded(const QString &streamKey, const QVideoFrame &frame);

private:
    struct Stream;
    void run(const std::shared_ptr<Stream> &stream);
    void deliver(const QString &streamKey, const std::shared_ptr<Stream> &stream);

    QThreadPool m_pool;
    QHash<QString, std::shared_ptr<Stream>> m_streams;
};

} // namespace afterimage
