// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// Small round badge with a crossed-out microphone or headphones.
Rectangle {
    id: badge
    property bool headphones: false
    width: 22
    height: 22
    radius: 11
    color: "#d9ed4245"

    Rectangle {
        visible: !badge.headphones
        anchors.centerIn: parent
        width: 6; height: 9; radius: 3
        color: "white"
    }
    Rectangle {
        visible: !badge.headphones
        anchors.horizontalCenter: parent.horizontalCenter
        y: 14; width: 8; height: 2; radius: 1
        color: "white"
    }
    Rectangle {
        visible: badge.headphones
        anchors.horizontalCenter: parent.horizontalCenter
        y: 5; width: 12; height: 12; radius: 6
        color: "transparent"
        border.color: "white"; border.width: 2
    }
    Rectangle {
        visible: badge.headphones
        x: 4; y: 11; width: 4; height: 6; radius: 1.5
        color: "white"
    }
    Rectangle {
        visible: badge.headphones
        x: 14; y: 11; width: 4; height: 6; radius: 1.5
        color: "white"
    }
    // Slash
    Rectangle {
        anchors.centerIn: parent
        width: 2.5; height: 22; radius: 1
        rotation: 45
        color: "#ed4245"
        border.color: "white"; border.width: 0.5
    }
}
