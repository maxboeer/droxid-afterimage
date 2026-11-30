// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Effects
import QtMultimedia
import DroxidAfterimage

Item {
    id: tile

    required property string tileId
    required property string participantId
    required property string displayName
    required property url avatarUrl
    required property bool speaking
    required property bool muted
    required property bool deafened
    required property bool isSelf
    required property string streamKey
    required property bool hasVideo
    required property bool isScreen

    readonly property real cornerRadius: Math.min(Settings.appearance.cornerRadius, height / 2)
    readonly property bool showVideo: videoLoader.item !== null && videoLoader.item.live
    property real appear: 0

    // Main.qml places the tiles itself; their size comes from these implicit values.
    implicitWidth: Settings.layout.tileWidth
    implicitHeight: Math.round(implicitWidth * 9 / 16)
    opacity: Settings.appearance.opacity * appear

    Behavior on appear { NumberAnimation { duration: 200 } }
    Component.onCompleted: appear = 1

    Item {
        id: content
        anchors.fill: parent
        layer.enabled: true
        layer.effect: MultiEffect {
            maskEnabled: true
            maskSource: mask
            maskThresholdMin: 0.5
            maskSpreadAtMin: 1.0
        }

        Rectangle {
            anchors.fill: parent
            color: tile.isScreen ? "#16171a" : Settings.appearance.tileColor
        }

        Avatar {
            anchors.centerIn: parent
            width: Math.round(parent.height * 0.5)
            height: width
            visible: !tile.showVideo && !tile.isScreen
            participantId: tile.participantId
            displayName: tile.displayName
            source: tile.avatarUrl
        }

        Loader {
            id: videoLoader
            anchors.fill: parent
            active: tile.streamKey !== ""
            visible: tile.showVideo
            sourceComponent: VideoLayer {
                streamKey: tile.streamKey
                fillMode: tile.isScreen ? VideoOutput.PreserveAspectFit : VideoOutput.PreserveAspectCrop
            }
        }

        Rectangle {
            id: nameBackground
            visible: Settings.appearance.showNames
            anchors.left: parent.left
            anchors.bottom: parent.bottom
            anchors.margins: 8
            width: Math.min(nameText.implicitWidth + 16, parent.width - 16)
            height: nameText.implicitHeight + 6
            // A rounded rectangle, not a capsule; scales with the name size.
            radius: Math.round(height / 5)
            color: "#99000000"

            Text {
                id: nameText
                anchors.centerIn: parent
                width: parent.width - 16
                text: tile.isScreen ? qsTr("%1 · screen").arg(tile.displayName) : tile.displayName
                // Names come from other people; never interpret them as markup.
                textFormat: Text.PlainText
                color: "white"
                font.pixelSize: Settings.appearance.nameSize
                elide: Text.ElideRight
            }
        }

        Row {
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: 8
            spacing: 4
            visible: !tile.isScreen && Settings.appearance.showStatusIcons
            StatusBadge { visible: tile.muted && !tile.deafened }
            StatusBadge { visible: tile.deafened; headphones: true }
        }
    }

    Item {
        id: mask
        anchors.fill: parent
        visible: false
        layer.enabled: true
        Rectangle {
            anchors.fill: parent
            radius: tile.cornerRadius
            color: "black"
        }
    }

    Rectangle {
        anchors.fill: parent
        radius: tile.cornerRadius
        color: "transparent"
        border.width: Settings.appearance.speakingBorderWidth
        border.color: Settings.appearance.speakingColor
        opacity: tile.speaking ? 1 : 0
        visible: opacity > 0 && border.width > 0
        Behavior on opacity { NumberAnimation { duration: 180 } }
    }
}
