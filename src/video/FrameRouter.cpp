#include "video/FrameRouter.h"

#include "ui/VideoFeed.h"

namespace dov {

namespace {
FrameRouter *s_instance = nullptr;
}

FrameRouter::FrameRouter(QObject *parent)
    : QObject(parent)
{
    Q_ASSERT(!s_instance);
    s_instance = this;
}

FrameRouter::~FrameRouter()
{
    s_instance = nullptr;
}

FrameRouter *FrameRouter::instance()
{
    return s_instance;
}

void FrameRouter::subscribe(const QString &streamKey, VideoFeed *feed)
{
    m_feeds.insert(streamKey, feed);
    const auto cached = m_lastFrames.constFind(streamKey);
    if (cached != m_lastFrames.cend())
        feed->present(*cached);
}

void FrameRouter::unsubscribe(const QString &streamKey, VideoFeed *feed)
{
    m_feeds.remove(streamKey, feed);
}

void FrameRouter::retainOnly(const QList<QString> &liveKeys)
{
    m_lastFrames.removeIf([&liveKeys](const auto &entry) { return !liveKeys.contains(entry.key()); });
}

void FrameRouter::deliver(const QString &streamKey, const QVideoFrame &frame)
{
    m_lastFrames.insert(streamKey, frame);
    const auto [begin, end] = m_feeds.equal_range(streamKey);
    for (auto it = begin; it != end; ++it)
        it.value()->present(frame);
}

} // namespace dov
