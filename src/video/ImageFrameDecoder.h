// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "video/FrameDecoder.h"

#include <QByteArray>

namespace afterimage {

/// Decodes streams whose frames are independent still images (JPEG, WebP)
/// through Qt's image plugins. Every frame stands on its own, so dropped
/// frames never corrupt later ones.
class ImageFrameDecoder : public FrameDecoder
{
public:
    /// @param format a QImageReader format name such as "jpeg".
    explicit ImageFrameDecoder(QByteArray format);

    QVideoFrame decode(const EncodedFrame &frame) override;

private:
    QByteArray m_format;
};

} // namespace afterimage
