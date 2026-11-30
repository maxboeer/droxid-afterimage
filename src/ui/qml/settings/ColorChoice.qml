// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

// A row of preset colour swatches plus a "custom" swatch opening a colour dialog.
RowLayout {
    id: root

    property color value
    property var presets: []
    property string dialogTitle: qsTr("Choose a colour")
    signal picked(color color)

    readonly property bool isPreset: presets.some(c => Qt.colorEqual(c, value))

    spacing: 8

    component Swatch: Rectangle {
        id: swatch
        property bool selected: false
        property string tip
        signal activated

        implicitWidth: 28
        implicitHeight: 28
        radius: width / 2
        border.width: 1
        border.color: Qt.alpha(root.palette.windowText, 0.35)
        activeFocusOnTab: true
        Accessible.role: Accessible.RadioButton
        Accessible.name: tip
        Accessible.checked: selected

        Rectangle {
            anchors.centerIn: parent
            width: parent.width + 8
            height: width
            radius: width / 2
            color: "transparent"
            border.width: 2
            border.color: root.palette.highlight
            visible: swatch.selected || swatch.activeFocus
            opacity: swatch.selected ? 1 : 0.5
        }
        TapHandler { onTapped: swatch.activated() }
        HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
        ToolTip.visible: hover.hovered && tip.length > 0
        ToolTip.delay: 600
        ToolTip.text: tip
        Keys.onSpacePressed: activated()
        Keys.onReturnPressed: activated()
    }

    Repeater {
        model: root.presets
        Swatch {
            required property color modelData
            color: modelData
            selected: Qt.colorEqual(modelData, root.value)
            tip: modelData.toString().toUpperCase()
            onActivated: root.picked(modelData)
        }
    }

    Swatch {
        id: custom
        color: root.isPreset ? "transparent" : root.value
        selected: !root.isPreset
        tip: qsTr("Custom colour…")
        onActivated: {
            dialog.selectedColor = root.value
            dialog.open()
        }

        Label {
            anchors.centerIn: parent
            visible: root.isPreset
            text: "…"
            font.bold: true
        }
    }

    ColorDialog {
        id: dialog
        title: root.dialogTitle
        onAccepted: root.picked(selectedColor)
    }
}
