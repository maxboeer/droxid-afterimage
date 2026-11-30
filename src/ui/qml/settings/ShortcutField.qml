// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DroxidAfterimage

// Shows a shortcut; a click starts capturing the next key combination.
RowLayout {
    id: root

    property string value
    signal chosen(string sequence)

    property bool capturing: false

    spacing: 4

    Button {
        id: field
        Layout.preferredWidth: 176
        text: root.capturing ? qsTr("Press a shortcut…")
                             : (root.value.length > 0 ? App.shortcutText(root.value) : qsTr("None"))
        checkable: true
        checked: root.capturing
        font.italic: root.capturing || root.value.length === 0
        onClicked: {
            root.capturing = true
            forceActiveFocus()
        }
        onActiveFocusChanged: if (!activeFocus) root.capturing = false

        Keys.onPressed: event => {
            if (!root.capturing)
                return
            event.accepted = true
            if (event.key === Qt.Key_Escape) {
                root.capturing = false
                return
            }
            const sequence = App.shortcutFromKeyEvent(event.key, event.modifiers)
            if (sequence.length > 0) {
                root.capturing = false
                root.chosen(sequence)
            }
        }
    }
    ToolButton {
        icon.name: "edit-clear"
        text: qsTr("Clear")
        display: AbstractButton.IconOnly
        enabled: root.value.length > 0
        ToolTip.visible: hovered
        ToolTip.delay: 600
        ToolTip.text: qsTr("Remove this shortcut")
        onClicked: {
            root.capturing = false
            root.chosen("")
        }
    }
}
