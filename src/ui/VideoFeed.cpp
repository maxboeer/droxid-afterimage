// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/VideoFeed.h"

#include "video/FrameRouter.h"

#include <chrono>

using namespace std::chrono_literals;

namespace afterimage {

VideoFeed::VideoFeed(QObject *parent)
    : QObject(parent)
{
    m_stallTimer.setSingleShot(true);
    m_stallTimer.setInterval(2s);
    connect(&m_stallTimer, &QTimer::timeout, this, [this] { setLive(false); });
}

VideoFeed::~VideoFeed()
{
    if (!m_streamKey.isEmpty() && FrameRouter::instance())
        FrameRouter::instance()->unsubscribe(m_streamKey, this);
}

void VideoFeed::setStreamKey(const QString &key)
{
    if (m_streamKey == key)
        return;

    FrameRouter *router = FrameRouter::instance();
    if (router && !m_streamKey.isEmpty())
        router->unsubscribe(m_streamKey, this);

    m_streamKey = key;
    m_stallTimer.stop();
    setLive(false);
    Q_EMIT streamKeyChanged();

    if (router && !m_streamKey.isEmpty())
        router->subscribe(m_streamKey, this);
}

void VideoFeed::setVideoSink(QVideoSink *sink)
{
    if (m_sink == sink)
        return;
    m_sink = sink;
    Q_EMIT videoSinkChanged();
}

void VideoFeed::present(const QVideoFrame &frame)
{
    if (m_sink)
        m_sink->setVideoFrame(frame);

    if (frame.size() != m_frameSize) {
        m_frameSize = frame.size();
        Q_EMIT frameSizeChanged();
    }
    m_stallTimer.start();
    setLive(true);
}

void VideoFeed::setLive(bool live)
{
    if (m_live == live)
        return;
    m_live = live;
    Q_EMIT liveChanged();
}

} // namespace afterimage
