// SPDX-License-Identifier: GPL-3.0-or-later
#include "video/FrameDecodePipeline.h"

#include <QBuffer>
#include <QImage>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace afterimage;

namespace {

EncodedFrame jpegFrame(const QString &key, int width, int height, QColor colour = Qt::red)
{
    QImage image(width, height, QImage::Format_RGB32);
    image.fill(colour);
    QBuffer buffer;
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "JPEG", 90);

    EncodedFrame frame;
    frame.streamKey = key;
    frame.codec = FrameCodec::Jpeg;
    frame.payload = buffer.data();
    return frame;
}

} // namespace

class FrameDecodePipelineTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void decodesJpegFrames()
    {
        FrameDecodePipeline pipeline;
        pipeline.setLiveStreams({u"a"_s, u"b"_s});
        QSignalSpy decoded(&pipeline, &FrameDecodePipeline::frameDecoded);

        pipeline.submit(jpegFrame(u"a"_s, 64, 48));
        QVERIFY(decoded.wait());
        QCOMPARE(decoded.first().at(0).toString(), u"a"_s);
        const auto frame = decoded.first().at(1).value<QVideoFrame>();
        QVERIFY(frame.isValid());
        QCOMPARE(frame.size(), QSize(64, 48));
    }

    void dropsUndecodableFramesAndKeepsGoing()
    {
        FrameDecodePipeline pipeline;
        pipeline.setLiveStreams({u"a"_s, u"b"_s});
        QSignalSpy decoded(&pipeline, &FrameDecodePipeline::frameDecoded);

        EncodedFrame broken = jpegFrame(u"a"_s, 8, 8);
        broken.payload = "this is not a picture";
        pipeline.submit(broken);
        QTest::qWait(150);
        QCOMPARE(decoded.count(), 0);

        pipeline.submit(jpegFrame(u"a"_s, 32, 32));
        QVERIFY(decoded.wait());
        QCOMPARE(decoded.count(), 1);
    }

    void underLoadTheNewestFrameOfEachStreamWins()
    {
        FrameDecodePipeline pipeline;
        pipeline.setLiveStreams({u"a"_s, u"b"_s});
        QSignalSpy decoded(&pipeline, &FrameDecodePipeline::frameDecoded);

        // Far more frames than can be decoded before the next one arrives;
        // the frame size encodes the submission order.
        const int count = 200;
        for (int i = 1; i <= count; ++i) {
            pipeline.submit(jpegFrame(u"a"_s, 100 + i, 50));
            pipeline.submit(jpegFrame(u"b"_s, 500 + i, 50));
        }

        QSize lastA, lastB;
        int previousA = 0;
        const auto drain = [&] {
            for (const auto &arguments : std::as_const(decoded)) {
                const QSize size = arguments.at(1).value<QVideoFrame>().size();
                if (arguments.at(0).toString() == "a"_L1) {
                    QVERIFY2(size.width() > previousA, "frames of one stream arrived out of order");
                    previousA = size.width();
                    lastA = size;
                } else {
                    lastB = size;
                }
            }
            decoded.clear();
        };
        QTRY_VERIFY_WITH_TIMEOUT((drain(), lastA.width() == 100 + count && lastB.width() == 500 + count), 5000);
    }

    void onlyLiveStreamsAreDecoded()
    {
        FrameDecodePipeline pipeline;
        QSignalSpy decoded(&pipeline, &FrameDecodePipeline::frameDecoded);

        // Nothing announced yet: an unknown key must not even create state.
        pipeline.submit(jpegFrame(u"a"_s, 16, 16));
        QTest::qWait(150);
        QCOMPARE(decoded.count(), 0);

        pipeline.setLiveStreams({u"a"_s});
        pipeline.submit(jpegFrame(u"a"_s, 16, 16));
        pipeline.submit(jpegFrame(u"other"_s, 16, 16));
        QVERIFY(decoded.wait());
        QTest::qWait(100);
        QCOMPARE(decoded.count(), 1);
        QCOMPARE(decoded.first().at(0).toString(), u"a"_s);

        // A stream that ended delivers nothing anymore, and may come back
        // under the same key later.
        pipeline.setLiveStreams({});
        pipeline.submit(jpegFrame(u"a"_s, 16, 16));
        QTest::qWait(150);
        QCOMPARE(decoded.count(), 1);
        pipeline.setLiveStreams({u"a"_s});
        pipeline.submit(jpegFrame(u"a"_s, 24, 24));
        QVERIFY(decoded.wait());
        QCOMPARE(decoded.last().at(1).value<QVideoFrame>().size(), QSize(24, 24));
    }

    void onlyTheDeclaredCodecDecodesAFrame()
    {
        FrameDecodePipeline pipeline;
        pipeline.setLiveStreams({u"a"_s});
        QSignalSpy decoded(&pipeline, &FrameDecodePipeline::frameDecoded);

        // A PNG labelled as JPEG must not be handed to the PNG decoder (or
        // any other installed image plugin) by content sniffing.
        QImage image(32, 32, QImage::Format_RGB32);
        image.fill(Qt::blue);
        QBuffer buffer;
        buffer.open(QIODevice::WriteOnly);
        QVERIFY(image.save(&buffer, "PNG"));
        EncodedFrame disguised;
        disguised.streamKey = u"a"_s;
        disguised.codec = FrameCodec::Jpeg;
        disguised.payload = buffer.data();
        pipeline.submit(disguised);
        QTest::qWait(200);
        QCOMPARE(decoded.count(), 0);
    }

    void refusesAbsurdlyLargePictures()
    {
        FrameDecodePipeline pipeline;
        pipeline.setLiveStreams({u"a"_s});
        QSignalSpy decoded(&pipeline, &FrameDecodePipeline::frameDecoded);

        // A flat-coloured JPEG of 5000x5000 is tiny as a file but would
        // decode to 100 MB.
        pipeline.submit(jpegFrame(u"a"_s, 5000, 5000));
        QTest::qWait(600);
        QCOMPARE(decoded.count(), 0);

        pipeline.submit(jpegFrame(u"a"_s, 64, 64));
        QVERIFY(decoded.wait());
    }
};

QTEST_MAIN(FrameDecodePipelineTest)
#include "tst_framedecodepipeline.moc"
