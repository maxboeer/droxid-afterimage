// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "discord/DiscordSource.h"

#include <QElapsedTimer>
#include <QHash>
#include <QImage>
#include <QTimer>

namespace afterimage {

/// A fake call for developing and testing the overlay without Discord:
/// a configurable number of participants, some with animated "camera"
/// pictures, one with a screen share, who take turns speaking and now and
/// then join, leave, mute or toggle their camera. The participant count is
/// limited to 1 .. 12.
class MockDiscordSource : public DiscordSource
{
    Q_OBJECT
public:
    explicit MockDiscordSource(int participantCount = 5, QObject *parent = nullptr);

    QString name() const override;
    void start() override;
    void stop() override;

protected:
    void captureOptionsChanged() override;

private:
    struct Slot {
        Participant participant; ///< Without streams; those are derived from the flags below.
        bool present = true;
        bool camera = true;
        bool portrait = false;
        bool screen = false;
        int hue = 0;
    };

    void rebuildCall();
    void publish();
    void advanceScenario();
    void advanceSpeaking();
    void renderFrames();
    QImage renderFrame(const QString &label, const QString &sub, int hue, QSize size, bool screen) const;

    QList<Slot> m_slots; ///< Everyone who ever was in the call, in call order.
    QHash<QString, QString> m_names; ///< stream key -> participant name
    QHash<QString, int> m_hues;
    QHash<QString, QSize> m_sizes;
    QHash<QString, bool> m_isScreen;
    QTimer m_speakTimer;
    qint64 m_frameCounter = 0;

    int m_participantCount;
    CallState m_call;
    QTimer m_frameTimer;
    QTimer m_scenarioTimer;
    QElapsedTimer m_clock;
    int m_scenarioStep = 0;
};

} // namespace afterimage
