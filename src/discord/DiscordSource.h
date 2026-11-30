// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/CallState.h"

#include <QObject>
#include <QString>
#include <QVideoFrame>

namespace afterimage {

/// What a source should capture. Sources honour as much of this as they can.
struct CaptureOptions {
    int maxWidth = 480; ///< Frames are scaled down to fit this box,
    int maxHeight = 360; ///< keeping their aspect ratio.
    int framesPerSecond = 20;
    double quality = 0.75; ///< 0..1, meaning depends on the codec in use.
    bool includeSelf = true; ///< Capture the local user's own streams too.
    bool includeScreens = true; ///< Capture "Go Live" screen shares.
    /// Keep Discord receiving video while its own window is hidden.
    bool keepVideoWhileHidden = true;

    bool operator==(const CaptureOptions &) const = default;
};

/// Abstract connection to Discord: publishes who is in the current voice call
/// and delivers their decoded video frames.
///
/// Concrete sources decide *how* that information is obtained (a script
/// injected into the desktop client, a mock generator for development, ...).
/// All signals are emitted on the thread the source lives in.
class DiscordSource : public QObject
{
    Q_OBJECT
public:
    enum class Status {
        Stopped,
        WaitingForDiscord, ///< Discord is not running or not reachable yet.
        Connecting,
        Ready, ///< Connected; call snapshots and frames flow.
        Error, ///< Needs user action; statusText() says what.
    };
    Q_ENUM(Status)

    explicit DiscordSource(QObject *parent = nullptr);
    ~DiscordSource() override;

    /// Short identifier for logs and the --source command line option.
    virtual QString name() const = 0;

    virtual void start() = 0;
    virtual void stop() = 0;

    /// May be called at any time, before or after start().
    void setCaptureOptions(const CaptureOptions &options);
    const CaptureOptions &captureOptions() const { return m_options; }

    Status status() const { return m_status; }
    QString statusText() const { return m_statusText; }

Q_SIGNALS:
    void statusChanged(afterimage::DiscordSource::Status status, const QString &text);
    /// Emitted whenever anything in the call changes; always a full snapshot.
    void callStateChanged(const afterimage::CallState &state);
    /// A decoded frame of the stream with VideoStream::key == streamKey.
    void videoFrame(const QString &streamKey, const QVideoFrame &frame);

protected:
    void setStatus(Status status, const QString &text = {});
    /// Called after the options changed, so a running source can re-apply them.
    virtual void captureOptionsChanged() {}

private:
    CaptureOptions m_options;
    Status m_status = Status::Stopped;
    QString m_statusText;
};

} // namespace afterimage
