#include "video/ImageFrameDecoder.h"

#include <QBuffer>
#include <QImage>
#include <QImageReader>

namespace dov {

ImageFrameDecoder::ImageFrameDecoder(QByteArray format)
    : m_format(std::move(format))
{
}

QVideoFrame ImageFrameDecoder::decode(const EncodedFrame &frame)
{
    QBuffer buffer;
    buffer.setData(frame.payload);
    buffer.open(QIODevice::ReadOnly);

    QImageReader reader(&buffer, m_format);
    const QImage image = reader.read();
    if (image.isNull())
        return {};
    return QVideoFrame(image);
}

} // namespace dov
