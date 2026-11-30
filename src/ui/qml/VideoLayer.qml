// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtMultimedia
import DroxidAfterimage

Item {
    id: layer
    property alias streamKey: feed.streamKey
    property int fillMode: VideoOutput.PreserveAspectCrop
    readonly property bool live: feed.live

    VideoOutput {
        id: output
        anchors.fill: parent
        fillMode: layer.fillMode
    }
    VideoFeed {
        id: feed
        videoSink: output.videoSink
    }
}
