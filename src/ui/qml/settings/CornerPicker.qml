// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import DroxidAfterimage

// A small drawing of a screen with a marker in each corner; the chosen corner
// shows where the overlay sits.
Item {
    id: root

    property int corner: LayoutSettings.Corner.TopRight
    signal picked(int corner)

    implicitWidth: 144
    implicitHeight: 90

    readonly property bool atRight: corner === LayoutSettings.Corner.TopRight
                                    || corner === LayoutSettings.Corner.BottomRight
    readonly property bool atBottom: corner === LayoutSettings.Corner.BottomLeft
                                     || corner === LayoutSettings.Corner.BottomRight

    Rectangle {
        id: screen
        anchors.fill: parent
        radius: 4
        color: Qt.alpha(palette.windowText, 0.06)
        border.width: 2
        border.color: Qt.alpha(palette.windowText, 0.45)

        Rectangle {
            id: preview
            width: 40
            height: 24
            radius: 3
            color: Qt.alpha(palette.highlight, 0.35)
            border.color: palette.highlight
            x: root.atRight ? screen.width - width - 8 : 8
            y: root.atBottom ? screen.height - height - 8 : 8
            Behavior on x { NumberAnimation { duration: 120 } }
            Behavior on y { NumberAnimation { duration: 120 } }
        }
    }

    component Marker: Rectangle {
        id: marker
        required property int cornerValue
        required property string tip
        readonly property bool selected: root.corner === cornerValue

        width: 20
        height: 20
        radius: 10
        color: selected ? palette.highlight : palette.window
        border.width: 2
        border.color: selected ? palette.highlight : Qt.alpha(palette.windowText, 0.45)
        activeFocusOnTab: true
        Accessible.role: Accessible.RadioButton
        Accessible.name: tip
        Accessible.checked: selected

        Rectangle {
            anchors.centerIn: parent
            width: 8
            height: 8
            radius: 4
            color: palette.highlightedText
            visible: marker.selected
        }
        Rectangle {
            anchors.centerIn: parent
            width: parent.width + 6
            height: width
            radius: width / 2
            color: "transparent"
            border.width: 2
            border.color: palette.highlight
            opacity: 0.5
            visible: marker.activeFocus && !marker.selected
        }
        TapHandler { onTapped: root.picked(marker.cornerValue) }
        HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
        ToolTip.visible: hover.hovered
        ToolTip.delay: 600
        ToolTip.text: tip
        Keys.onSpacePressed: root.picked(cornerValue)
        Keys.onReturnPressed: root.picked(cornerValue)
    }

    Marker { x: -6; y: -6; cornerValue: LayoutSettings.Corner.TopLeft; tip: qsTr("Top left") }
    Marker { x: root.width - width + 6; y: -6; cornerValue: LayoutSettings.Corner.TopRight; tip: qsTr("Top right") }
    Marker { x: -6; y: root.height - height + 6; cornerValue: LayoutSettings.Corner.BottomLeft; tip: qsTr("Bottom left") }
    Marker {
        x: root.width - width + 6
        y: root.height - height + 6
        cornerValue: LayoutSettings.Corner.BottomRight
        tip: qsTr("Bottom right")
    }
}
