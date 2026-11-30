#include "video/FrameDecodePipeline.h"

#include "video/FrameDecoder.h"

#include <QMetaObject>

#include <algorithm>
#include <optional>

namespace dov {

struct FrameDecodePipeline::Stream {
    QMutex mutex;
    std::optional<EncodedFrame> waiting; // guarded by mutex
    bool running = false; // guarded by mutex

    // Only touched by the one task that is running for this stream.
    std::unique_ptr<FrameDecoder> decoder;
    FrameCodec decoderCodec{};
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

void FrameDecodePipeline::submit(const EncodedFrame &frame)
{
    std::shared_ptr<Stream> &stream = m_streams[frame.streamKey];
    if (!stream)
        stream = std::make_shared<Stream>();

    QMutexLocker locker(&stream->mutex);
    stream->waiting = frame;
    if (stream->running)
        return; // the running task picks the new frame up when it is done
    stream->running = true;
    locker.unlock();

    m_pool.start([this, stream] { run(stream); });
}

void FrameDecodePipeline::retainOnly(const QList<QString> &liveKeys)
{
    m_streams.removeIf([&liveKeys](const auto &entry) { return !liveKeys.contains(entry.key()); });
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
        QMetaObject::invokeMethod(
            this, [this, key = encoded.streamKey, decoded] { Q_EMIT frameDecoded(key, decoded); },
            Qt::QueuedConnection);
    }
}

} // namespace dov
