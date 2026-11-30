// SPDX-License-Identifier: GPL-3.0-or-later
#include "video/FrameRouter.h"

#include "ui/VideoFeed.h"

#include <QPointer>

namespace afterimage {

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

void FrameRouter::setLiveStreams(const QList<QString> &streamKeys)
{
    m_liveStreams = QSet<QString>(streamKeys.cbegin(), streamKeys.cend());
    m_lastFrames.removeIf([this](const auto &entry) { return !m_liveStreams.contains(entry.key()); });
}

void FrameRouter::deliver(const QString &streamKey, const QVideoFrame &frame)
{
    if (!m_liveStreams.contains(streamKey))
        return;
    m_lastFrames.insert(streamKey, frame);

    // present() emits signals; a handler may subscribe, unsubscribe or
    // destroy feeds. Work on a snapshot that notices destroyed feeds.
    QList<QPointer<VideoFeed>> feeds;
    const auto [begin, end] = std::as_const(m_feeds).equal_range(streamKey);
    for (auto it = begin; it != end; ++it)
        feeds.append(it.value());
    for (const QPointer<VideoFeed> &feed : std::as_const(feeds)) {
        if (feed && feed->streamKey() == streamKey)
            feed->present(frame);
    }
}

} // namespace afterimage
