// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "video/EncodedFrame.h"

#include <QVideoFrame>

#include <memory>

namespace afterimage {

/// Turns the compressed frames of ONE stream into displayable frames.
///
/// A decoder instance belongs to a single stream and is only ever called from
/// one thread at a time, so stateful codecs (inter-frame prediction) fit the
/// same interface as the stateless image codecs (JPEG, WebP).
class FrameDecoder
{
public:
    virtual ~FrameDecoder();

    /// Returns an invalid QVideoFrame when the payload can not be decoded.
    virtual QVideoFrame decode(const EncodedFrame &frame) = 0;

    /// Creates the decoder for a codec, or nullptr if it is not supported.
    static std::unique_ptr<FrameDecoder> create(FrameCodec codec);
};

} // namespace afterimage
