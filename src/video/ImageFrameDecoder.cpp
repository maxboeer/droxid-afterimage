// SPDX-License-Identifier: GPL-3.0-or-later
#include "video/ImageFrameDecoder.h"

#include <QBuffer>
#include <QImage>
#include <QImageReader>

namespace afterimage {

namespace {

// Far above anything an overlay tile needs. The limit bounds the memory a
// single frame can make the decoder allocate, whatever its header claims.
constexpr int maxFrameEdge = 4096;

} // namespace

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
    // Only the declared codec may decode the payload. By default Qt would
    // fall back to guessing the format from the content, which exposes every
    // installed image plugin (SVG, TIFF, ...) to data from outside.
    reader.setAutoDetectImageFormat(false);
    reader.setDecideFormatFromContent(false);

    const QSize size = reader.size();
    if (!size.isValid() || size.width() > maxFrameEdge || size.height() > maxFrameEdge)
        return {};

    const QImage image = reader.read();
    if (image.isNull())
        return {};
    return QVideoFrame(image);
}

} // namespace afterimage
