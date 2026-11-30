// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Effects

Item {
    id: avatar
    required property string participantId
    required property string displayName
    property url source

    readonly property color fallbackColor: {
        let h = 0
        for (let i = 0; i < participantId.length; ++i)
            h = (h * 31 + participantId.charCodeAt(i)) % 360
        return Qt.hsla(h / 360, 0.5, 0.42, 1)
    }
    readonly property string initials: {
        const parts = displayName.trim().split(/[\s\-_.]+/).filter(p => p.length > 0)
        if (parts.length === 0)
            return "?"
        const first = Array.from(parts[0])[0]
        const last = parts.length > 1 ? Array.from(parts[parts.length - 1])[0] : ""
        return (first + last).toUpperCase()
    }

    Rectangle {
        anchors.fill: parent
        radius: width / 2
        color: avatar.fallbackColor
        visible: image.status !== Image.Ready

        Text {
            anchors.centerIn: parent
            text: avatar.initials
            textFormat: Text.PlainText
            color: "white"
            font.pixelSize: avatar.height * 0.4
            font.bold: true
        }
    }

    Image {
        id: image
        anchors.fill: parent
        source: avatar.source
        sourceSize: Qt.size(avatar.width * 2, avatar.height * 2)
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        visible: false
        layer.enabled: status === Image.Ready
        layer.effect: MultiEffect {
            maskEnabled: true
            maskSource: avatarMask
            maskThresholdMin: 0.5
            maskSpreadAtMin: 1.0
        }
    }
    Item {
        id: avatarMask
        anchors.fill: parent
        visible: false
        layer.enabled: image.status === Image.Ready
        Rectangle {
            anchors.fill: parent
            radius: width / 2
            color: "black"
        }
    }
    // The image is only shown through its masked layer.
    Binding { target: image; property: "visible"; value: image.status === Image.Ready }
}
