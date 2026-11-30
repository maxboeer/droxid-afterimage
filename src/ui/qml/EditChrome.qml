// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import DroxidAfterimage

// What is drawn on top of the scene in edit mode: a frame around the tiles
// for dragging them, a handle for resizing, and a small toolbar. It only
// reports what the user does; Main.qml decides what that means.
Item {
    id: chrome

    required property rect contentRect
    /// Which corner of the content carries the resize handle.
    required property bool handleLeft
    required property bool handleTop
    required property int tilesPerRow

    signal moveStarted()
    signal moved(point translation)
    signal moveFinished()
    signal resizeStarted()
    signal resized(point translation)
    signal resizeFinished()
    signal tilesPerRowRequested(int count)
    signal settingsRequested()
    signal done()

    readonly property color accent: "#5865f2"
    readonly property int framePadding: 6

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 48
        text: qsTr("Drag the tiles to move them, drag the round handle to resize them. Press Esc or Done when finished.")
        color: "white"
        font.pixelSize: 16
        style: Text.Outline
        styleColor: "#c0000000"
    }

    Rectangle {
        id: frame
        objectName: "editFrame"
        x: chrome.contentRect.x - chrome.framePadding
        y: chrome.contentRect.y - chrome.framePadding
        width: chrome.contentRect.width + 2 * chrome.framePadding
        height: chrome.contentRect.height + 2 * chrome.framePadding
        radius: 12
        color: frameHover.hovered || frameDrag.active ? "#265865f2" : "transparent"
        border.color: chrome.accent
        border.width: 2

        HoverHandler {
            id: frameHover
            cursorShape: frameDrag.active ? Qt.ClosedHandCursor : Qt.OpenHandCursor
        }
        DragHandler {
            id: frameDrag
            target: null
            dragThreshold: 2
            onActiveChanged: active ? chrome.moveStarted() : chrome.moveFinished()
            onActiveTranslationChanged: if (active) chrome.moved(Qt.point(activeTranslation.x, activeTranslation.y))
        }
    }

    Rectangle {
        id: handle
        objectName: "resizeHandle"
        width: 22
        height: 22
        radius: 11
        x: (chrome.handleLeft ? frame.x : frame.x + frame.width) - width / 2
        y: (chrome.handleTop ? frame.y : frame.y + frame.height) - height / 2
        color: handleHover.hovered || handleDrag.active ? "white" : chrome.accent
        border.color: "white"
        border.width: 2

        HoverHandler {
            id: handleHover
            cursorShape: chrome.handleLeft === chrome.handleTop ? Qt.SizeFDiagCursor : Qt.SizeBDiagCursor
        }
        DragHandler {
            id: handleDrag
            target: null
            dragThreshold: 2
            onActiveChanged: active ? chrome.resizeStarted() : chrome.resizeFinished()
            onActiveTranslationChanged: if (active) chrome.resized(Qt.point(activeTranslation.x, activeTranslation.y))
        }
    }

    Rectangle {
        id: toolbar
        readonly property int gap: 14
        // Below the tiles if there is room, otherwise above them.
        readonly property bool below: frame.y + frame.height + gap + height <= chrome.height - 8
        x: Math.max(8, Math.min(chrome.width - width - 8, frame.x))
        y: below ? frame.y + frame.height + gap : Math.max(8, frame.y - gap - height)
        width: buttons.implicitWidth + 16
        height: buttons.implicitHeight + 12
        radius: 10
        color: "#f2232428"
        border.color: "#40ffffff"
        border.width: 1

        Row {
            id: buttons
            anchors.centerIn: parent
            spacing: 6

            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Tiles per row")
                color: "#dbdee1"
                font.pixelSize: 13
                rightPadding: 4
                leftPadding: 4
            }
            EditButton {
                text: "−"
                enabled: chrome.tilesPerRow > 1
                onClicked: chrome.tilesPerRowRequested(chrome.tilesPerRow - 1)
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                width: 18
                horizontalAlignment: Text.AlignHCenter
                text: chrome.tilesPerRow
                color: "white"
                font.pixelSize: 14
                font.bold: true
            }
            EditButton {
                text: "+"
                enabled: chrome.tilesPerRow < Settings.layout.maxColumns
                onClicked: chrome.tilesPerRowRequested(chrome.tilesPerRow + 1)
            }
            Item { width: 8; height: 1 }
            EditButton {
                text: qsTr("Settings…")
                onClicked: chrome.settingsRequested()
            }
            EditButton {
                objectName: "doneButton"
                text: qsTr("Done")
                highlighted: true
                onClicked: chrome.done()
            }
        }
    }
}
