// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// Small round badge with a crossed-out microphone or headphones.
Rectangle {
    id: badge
    property bool headphones: false
    width: 22
    height: 22
    radius: width / 2
    color: "#ed4245"
    // The symbol paints over the badge in the badge's own colour, so the
    // translucency is applied to the finished badge as a whole.
    opacity: 0.85
    layer.enabled: true

    Image {
        anchors.centerIn: parent
        width: 18
        height: 18
        // Rendered from the vector file at the size shown, so it stays sharp.
        sourceSize: Qt.size(width, height)
        source: badge.headphones ? "icons/headphones-off.svg" : "icons/microphone-off.svg"
    }
}
