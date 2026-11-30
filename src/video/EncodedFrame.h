// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QString>

namespace afterimage {

/// Wire codecs a source may deliver. The numeric values are part of the wire
/// protocol between the injected agent and the overlay (see AgentServer.h);
/// the agent only sends Jpeg.
enum class FrameCodec : quint8 {
    Jpeg = 1,
    WebP = 2,
};

/// One compressed frame as it arrives from a source, before decoding.
struct EncodedFrame {
    QString streamKey;
    FrameCodec codec = FrameCodec::Jpeg;
    double timestampMs = 0; ///< Capture time on the sender's clock.
    QByteArray payload;
};

} // namespace afterimage
