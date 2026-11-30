// SPDX-License-Identifier: GPL-3.0-or-later
#include "video/FrameDecodePipeline.h"

#include "video/FrameDecoder.h"

#include <QMetaObject>
#include <QMutex>

#include <algorithm>
#include <optional>

namespace afterimage {

struct FrameDecodePipeline::Stream {
    QMutex mutex;
    // Guarded by mutex:
    std::optional<EncodedFrame> waiting; ///< Newest frame not yet decoded.
    bool running = false; ///< A pool task is working on this stream.
    QVideoFrame decoded; ///< Newest frame not yet handed to the GUI thread.
    bool deliveryQueued = false; ///< A deliver() call is on its way.

    // Only touched by the one task that is running for this stream.
    std::unique_ptr<FrameDecoder> decoder;
    FrameCodec decoderCodec = FrameCodec::Jpeg;
};

FrameDecodePipeline::FrameDecodePipeline(QObject *parent)
    : QObject(parent)
{
    m_pool.setMaxThreadCount(std::clamp(QThread::idealThreadCount() / 2, 1, 4));
}

FrameDecodePipeline::~FrameDecodePipeline()
{
    m_pool.clear();
    m_pool.waitForDone();
}

void FrameDecodePipeline::setLiveStreams(const QList<QString> &streamKeys)
{
    m_streams.removeIf([&streamKeys](const auto &entry) { return !streamKeys.contains(entry.key()); });
    for (const QString &key : streamKeys) {
        std::shared_ptr<Stream> &stream = m_streams[key];
        if (!stream)
            stream = std::make_shared<Stream>();
    }
}

void FrameDecodePipeline::submit(const EncodedFrame &frame)
{
    const std::shared_ptr<Stream> stream = m_streams.value(frame.streamKey);
    if (!stream)
        return;

    QMutexLocker locker(&stream->mutex);
    stream->waiting = frame;
    if (stream->running)
        return; // the running task picks the new frame up when it is done
    stream->running = true;
    locker.unlock();

    m_pool.start([this, stream] { run(stream); });
}

void FrameDecodePipeline::run(const std::shared_ptr<Stream> &stream)
{
    for (;;) {
        EncodedFrame encoded;
        {
            QMutexLocker locker(&stream->mutex);
            if (!stream->waiting) {
                stream->running = false;
                return;
            }
            encoded = std::move(*stream->waiting);
            stream->waiting.reset();
        }

        if (!stream->decoder || stream->decoderCodec != encoded.codec) {
            stream->decoder = FrameDecoder::create(encoded.codec);
            stream->decoderCodec = encoded.codec;
        }
        if (!stream->decoder)
            continue;

        QVideoFrame decoded = stream->decoder->decode(encoded);
        if (!decoded.isValid())
            continue;

        // At most one delivery per stream is ever queued; if the GUI thread
        // is busy, newer frames replace the one it has not fetched yet.
        QMutexLocker locker(&stream->mutex);
        stream->decoded = std::move(decoded);
        if (stream->deliveryQueued)
            continue;
        stream->deliveryQueued = true;
        locker.unlock();
        QMetaObject::invokeMethod(
            this, [this, key = encoded.streamKey, stream] { deliver(key, stream); }, Qt::QueuedConnection);
    }
}

void FrameDecodePipeline::deliver(const QString &streamKey, const std::shared_ptr<Stream> &stream)
{
    QVideoFrame frame;
    {
        QMutexLocker locker(&stream->mutex);
        frame = std::move(stream->decoded);
        stream->decoded = {};
        stream->deliveryQueued = false;
    }
    // The stream may have ended (or been replaced) while the call was queued.
    if (frame.isValid() && m_streams.value(streamKey) == stream)
        Q_EMIT frameDecoded(streamKey, frame);
}

} // namespace afterimage
