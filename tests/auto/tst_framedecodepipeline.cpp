#include "video/FrameDecodePipeline.h"

#include <QBuffer>
#include <QImage>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace dov;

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

    void retainOnlyForgetsOtherStreams()
    {
        FrameDecodePipeline pipeline;
        QSignalSpy decoded(&pipeline, &FrameDecodePipeline::frameDecoded);
        pipeline.submit(jpegFrame(u"a"_s, 16, 16));
        QVERIFY(decoded.wait());

        pipeline.retainOnly({});
        // A stream may come back under the same key; it simply starts afresh.
        pipeline.submit(jpegFrame(u"a"_s, 24, 24));
        QVERIFY(decoded.wait());
        QCOMPARE(decoded.last().at(1).value<QVideoFrame>().size(), QSize(24, 24));
    }
};

QTEST_MAIN(FrameDecodePipelineTest)
#include "tst_framedecodepipeline.moc"
