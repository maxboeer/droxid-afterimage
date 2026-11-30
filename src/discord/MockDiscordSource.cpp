// SPDX-License-Identifier: GPL-3.0-or-later
#include "discord/MockDiscordSource.h"

#include <QBuffer>
#include <QLinearGradient>
#include <QPainter>
#include <QRandomGenerator>

#include <algorithm>
#include <chrono>
#include <cmath>

using namespace std::chrono_literals;
using namespace Qt::StringLiterals;

namespace afterimage {

namespace {

const QStringList kNames = {u"Max"_s,       u"Alice"_s,  u"Bob Builder"_s, u"Charlotte"_s, u"Dmitri"_s, u"Eva-Maria"_s,
                            u"Fatima"_s,    u"Grzegorz"_s, u"Hiroshi"_s,   u"Ingrid"_s,    u"Jörg"_s,   u"Kwame"_s};

QUrl makeAvatar(const QString &name, int hue)
{
    QImage img(128, 128, QImage::Format_ARGB32_Premultiplied);
    img.fill(QColor::fromHsl(hue, 160, 110));
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::white);
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(QRectF(24, 24, 80, 80));
    QFont f;
    f.setPixelSize(56);
    f.setBold(true);
    p.setFont(f);
    p.drawText(img.rect(), Qt::AlignCenter, name.left(1));
    p.end();

    QByteArray png;
    QBuffer buf(&png);
    buf.open(QIODevice::WriteOnly);
    img.save(&buf, "PNG");
    return QUrl(u"data:image/png;base64,"_s + QString::fromLatin1(png.toBase64()));
}

} // namespace

MockDiscordSource::MockDiscordSource(int participantCount, QObject *parent)
    : DiscordSource(parent)
    , m_participantCount(std::clamp(participantCount, 1, int(kNames.size())))
{
    connect(&m_frameTimer, &QTimer::timeout, this, &MockDiscordSource::renderFrames);
    m_scenarioTimer.setInterval(4s);
    connect(&m_scenarioTimer, &QTimer::timeout, this, &MockDiscordSource::advanceScenario);
    m_speakTimer.setInterval(1100ms);
    connect(&m_speakTimer, &QTimer::timeout, this, &MockDiscordSource::advanceSpeaking);
}

QString MockDiscordSource::name() const
{
    return QStringLiteral("mock");
}

void MockDiscordSource::start()
{
    rebuildCall();
    m_clock.start();
    m_scenarioStep = 0;
    m_frameTimer.setInterval(1000 / std::max(1, captureOptions().framesPerSecond));
    m_frameTimer.start();
    m_scenarioTimer.start();
    m_speakTimer.start();
    setStatus(Status::Ready);
    publish();
}

void MockDiscordSource::stop()
{
    m_frameTimer.stop();
    m_scenarioTimer.stop();
    m_speakTimer.stop();
    m_call = {};
    m_slots.clear();
    m_names.clear();
    setStatus(Status::Stopped);
    Q_EMIT callStateChanged(m_call);
}

void MockDiscordSource::captureOptionsChanged()
{
    m_frameTimer.setInterval(1000 / std::max(1, captureOptions().framesPerSecond));
    if (status() == Status::Ready)
        publish();
}

void MockDiscordSource::rebuildCall()
{
    m_slots.clear();
    for (int i = 0; i < m_participantCount; ++i) {
        Slot s;
        s.hue = (i * 47) % 360;
        s.participant.id = QString::number(100000000000000000LL + i);
        s.participant.displayName = kNames.at(i);
        s.participant.isSelf = i == 0;
        s.participant.muted = i % 4 == 2;
        s.participant.deafened = i % 6 == 5;
        s.camera = i % 3 != 2;
        s.portrait = i == 1;
        s.screen = i == std::min(1, m_participantCount - 1);
        if (i == 2 || i == 4)
            s.participant.avatarUrl = makeAvatar(s.participant.displayName, s.hue);
        m_slots.append(s);
    }
}

void MockDiscordSource::publish()
{
    m_call = {};
    m_call.inCall = true;
    m_call.channelId = u"900000000000000001"_s;
    m_call.channelName = u"Mock Voice"_s;
    m_names.clear();
    m_hues.clear();
    m_sizes.clear();
    m_isScreen.clear();

    const CaptureOptions &o = captureOptions();
    for (const Slot &s : std::as_const(m_slots)) {
        if (!s.present)
            continue;
        Participant p = s.participant;
        auto addStream = [&](StreamKind kind, QSize aspect) {
            VideoStream vs;
            vs.kind = kind;
            vs.key = (kind == StreamKind::Camera ? u"cam:"_s : u"screen:"_s) + p.id;
            m_names.insert(vs.key, p.displayName);
            m_hues.insert(vs.key, kind == StreamKind::Screen ? (s.hue + 180) % 360 : s.hue);
            m_sizes.insert(vs.key, aspect.scaled(o.maxWidth, o.maxHeight, Qt::KeepAspectRatio));
            m_isScreen.insert(vs.key, kind == StreamKind::Screen);
            p.streams.append(vs);
        };
        if (s.camera && (!p.isSelf || o.includeSelf))
            addStream(StreamKind::Camera, s.portrait ? QSize(3, 4) : QSize(16, 9));
        if (s.screen && o.includeScreens)
            addStream(StreamKind::Screen, QSize(16, 9));
        m_call.participants.append(p);
    }
    Q_EMIT callStateChanged(m_call);
}

void MockDiscordSource::advanceSpeaking()
{
    QList<int> candidates;
    for (int i = 0; i < m_slots.size(); ++i) {
        if (m_slots.at(i).present && !m_slots.at(i).participant.muted)
            candidates.append(i);
    }
    for (Slot &s : m_slots)
        s.participant.speaking = false;
    auto *rng = QRandomGenerator::global();
    if (!candidates.isEmpty() && rng->bounded(5) != 0) {
        m_slots[candidates.at(rng->bounded(int(candidates.size())))].participant.speaking = true;
        if (rng->bounded(4) == 0)
            m_slots[candidates.at(rng->bounded(int(candidates.size())))].participant.speaking = true;
    }
    publish();
}

void MockDiscordSource::advanceScenario()
{
    const int step = m_scenarioStep++;
    const int n = int(m_slots.size());
    if (n < 2)
        return;
    // Slot 0 is the local user and never leaves.
    auto pick = [&](int offset) { return 1 + (step / 4 + offset) % (n - 1); };

    switch (step % 4) {
    case 0:
        m_slots[pick(0)].camera = !m_slots[pick(0)].camera;
        break;
    case 1:
        m_slots[pick(1)].present = false;
        m_slots[pick(1)].participant.speaking = false;
        break;
    case 2:
        // Rejoin at the end of the list, which also reorders the tiles.
        for (int i = 0; i < n; ++i) {
            if (!m_slots.at(i).present) {
                Slot s = m_slots.takeAt(i);
                s.present = true;
                m_slots.append(s);
                break;
            }
        }
        break;
    default:
        m_slots[pick(2)].participant.muted = !m_slots[pick(2)].participant.muted;
        break;
    }
    publish();
}

QImage MockDiscordSource::renderFrame(const QString &label, const QString &sub, int hue, QSize size, bool screen) const
{
    QImage img(size, QImage::Format_ARGB32_Premultiplied);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing);
    const double t = m_clock.elapsed() / 1000.0;
    const int w = size.width();
    const int h = size.height();

    if (screen) {
        p.fillRect(img.rect(), QColor(30, 32, 38));
        p.fillRect(QRect(0, 0, w, h / 14), QColor(50, 54, 64));
        QFont f(u"monospace"_s);
        f.setPixelSize(std::max(8, h / 16));
        p.setFont(f);
        p.setPen(QColor(140, 220, 160));
        for (int line = 0; line < 8; ++line) {
            const QString text = u"$ build --target %1 [%2%]"_s.arg(line).arg((m_frameCounter / 3 + line * 13) % 100);
            p.drawText(QPointF(w * 0.03, h * 0.2 + line * h / 11.0), text);
        }
        // The border makes cropping visible.
        p.setPen(QPen(QColor::fromHsl(hue, 200, 140), 3));
        p.setBrush(Qt::NoBrush);
        p.drawRect(img.rect().adjusted(1, 1, -2, -2));
    } else {
        QLinearGradient g(0, 0, w, h);
        g.setColorAt(0, QColor::fromHsl(hue, 190, 90));
        g.setColorAt(1, QColor::fromHsl((hue + 60) % 360, 190, 150));
        p.fillRect(img.rect(), g);
    }

    const double r = h * 0.09;
    const double bx = r + (w - 2 * r) * (0.5 + 0.5 * std::sin(t * 1.7));
    const double by = r + (h - 2 * r) * (0.5 + 0.5 * std::sin(t * 2.3 + 1));
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 255, 255, 200));
    p.drawEllipse(QPointF(bx, by), r, r);

    QFont f;
    f.setPixelSize(std::max(10, h / 9));
    f.setBold(true);
    p.setFont(f);
    p.setPen(Qt::white);
    p.drawText(QRect(0, h * 3 / 10, w, h / 4), Qt::AlignCenter, label);
    f.setPixelSize(std::max(8, h / 14));
    f.setBold(false);
    p.setFont(f);
    p.drawText(QRect(0, h * 11 / 20, w, h / 6), Qt::AlignCenter,
               u"%1  #%2  %3x%4"_s.arg(sub).arg(m_frameCounter).arg(w).arg(h));
    p.end();
    return img;
}

void MockDiscordSource::renderFrames()
{
    ++m_frameCounter;
    for (auto it = m_names.cbegin(); it != m_names.cend(); ++it) {
        const QString &key = it.key();
        const bool screen = m_isScreen.value(key);
        const QSize size = m_sizes.value(key);
        if (size.isEmpty())
            continue;
        const QImage img = renderFrame(it.value(), screen ? u"screen"_s : u"camera"_s, m_hues.value(key), size, screen);
        Q_EMIT videoFrame(key, QVideoFrame(img));
    }
}

} // namespace afterimage
