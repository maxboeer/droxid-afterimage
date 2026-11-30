#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QVideoFrame>

namespace dov {

class VideoFeed;

/// Hands decoded frames to whichever on-screen tiles show their stream.
///
/// Sources push frames in with deliver(); VideoFeed objects created from QML
/// subscribe by stream key. The router remembers the most recent frame per
/// stream so a tile created later shows a picture immediately.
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

    /// Forgets cached frames of streams that are not in @p liveKeys anymore.
    void retainOnly(const QList<QString> &liveKeys);

public Q_SLOTS:
    void deliver(const QString &streamKey, const QVideoFrame &frame);

private:
    QMultiHash<QString, VideoFeed *> m_feeds;
    QHash<QString, QVideoFrame> m_lastFrames;
};

} // namespace dov
