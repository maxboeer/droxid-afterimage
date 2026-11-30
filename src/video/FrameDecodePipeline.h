#pragma once

#include "video/EncodedFrame.h"

#include <QHash>
#include <QMutex>
#include <QObject>
#include <QThreadPool>
#include <QVideoFrame>

#include <memory>

namespace dov {

/// Decodes the frames of many streams off the GUI thread.
///
/// Streams are decoded in parallel, but each stream strictly in order by its
/// own decoder. If frames of a stream arrive faster than they can be decoded,
/// only the newest waiting one is kept: for a live picture a late frame is
/// worth nothing.
class FrameDecodePipeline : public QObject
{
    Q_OBJECT
public:
    explicit FrameDecodePipeline(QObject *parent = nullptr);
    ~FrameDecodePipeline() override;

    /// Queues a frame; returns immediately. Call from the object's thread.
    void submit(const EncodedFrame &frame);

    /// Drops the decoders of streams not in @p liveKeys.
    void retainOnly(const QList<QString> &liveKeys);

Q_SIGNALS:
    /// Emitted in the object's thread.
    void frameDecoded(const QString &streamKey, const QVideoFrame &frame);

private:
    struct Stream;
    void run(const std::shared_ptr<Stream> &stream);

    QThreadPool m_pool;
    QHash<QString, std::shared_ptr<Stream>> m_streams;
};

} // namespace dov
