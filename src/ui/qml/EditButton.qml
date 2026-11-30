// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// A minimal push button for the edit mode toolbar. The overlay scene avoids
// Qt Quick Controls so that it stays as light as possible.
Rectangle {
    id: button

    property alias text: label.text
    property bool highlighted: false
    signal clicked()

    implicitWidth: Math.max(30, label.implicitWidth + 20)
    implicitHeight: 30
    radius: 6
    opacity: enabled ? 1 : 0.4
    color: highlighted ? (hover.hovered ? "#6d78f5" : "#5865f2") : (hover.hovered ? "#4e5058" : "#3a3c42")

    Text {
        id: label
        anchors.centerIn: parent
        color: "white"
        font.pixelSize: 13
        font.bold: button.highlighted
    }
    HoverHandler {
        id: hover
        cursorShape: Qt.PointingHandCursor
    }
    TapHandler {
        onTapped: button.clicked()
    }
}
