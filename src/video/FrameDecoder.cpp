// SPDX-License-Identifier: GPL-3.0-or-later
#include "video/FrameDecoder.h"

#include "video/ImageFrameDecoder.h"

namespace afterimage {

FrameDecoder::~FrameDecoder() = default;

std::unique_ptr<FrameDecoder> FrameDecoder::create(FrameCodec codec)
{
    switch (codec) {
    case FrameCodec::Jpeg:
        return std::make_unique<ImageFrameDecoder>(QByteArrayLiteral("jpeg"));
    case FrameCodec::WebP:
        return std::make_unique<ImageFrameDecoder>(QByteArrayLiteral("webp"));
    }
    return nullptr;
}

} // namespace afterimage
