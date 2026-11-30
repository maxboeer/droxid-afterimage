// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DroxidAfterimage

SettingsPage {
    title: qsTr("Shortcuts & start-up")
    intro: qsTr("Control the overlay from the keyboard and choose whether it starts with your session.")
    group: Settings.shortcuts

    SectionHeader { text: qsTr("Keyboard shortcuts") }

    Label {
        Layout.fillWidth: true
        Layout.topMargin: 8
        visible: !App.globalShortcutsAvailable
        wrapMode: Text.WordWrap
        textFormat: Text.StyledText
        text: qsTr("This desktop manages global shortcuts in its own settings. Create keyboard shortcuts there that run these commands:")
    }
    ColumnLayout {
        Layout.fillWidth: true
        Layout.topMargin: 8
        visible: !App.globalShortcutsAvailable
        spacing: 8

        component Command: RowLayout {
            property alias command: field.text
            property string what
            Layout.fillWidth: true
            spacing: 16
            TextField {
                id: field
                Layout.preferredWidth: 280
                readOnly: true
                selectByMouse: true
                font.family: "monospace"
            }
            Label {
                Layout.fillWidth: true
                text: parent.what
                wrapMode: Text.WordWrap
                color: Qt.alpha(palette.windowText, 0.65)
            }
        }
        Command { command: App.launchCommand + " --toggle-edit"; what: qsTr("Move and resize the overlay") }
        Command { command: App.launchCommand + " --toggle"; what: qsTr("Show or hide the overlay") }
    }

    SettingRow {
        visible: App.globalShortcutsAvailable
        title: qsTr("Move and resize")
        description: qsTr("Switches the overlay into the mode where you can drag and resize it with the mouse.")
        ShortcutField {
            value: Settings.shortcuts.editLayout
            onChosen: sequence => Settings.shortcuts.editLayout = sequence
        }
    }
    SettingRow {
        visible: App.globalShortcutsAvailable
        title: qsTr("Show or hide the overlay")
        description: qsTr("Hides all tiles until you press it again, for example while sharing your own screen.")
        ShortcutField {
            value: Settings.shortcuts.toggleOverlay
            onChosen: sequence => Settings.shortcuts.toggleOverlay = sequence
        }
    }

    SectionHeader { text: qsTr("Start-up") }

    SettingRow {
        title: qsTr("Start with the session")
        description: qsTr("Launch the overlay in the background when you log in, so it is ready when a call starts.")
        Switch {
            checked: App.autostart
            onToggled: App.autostart = checked
        }
    }
}
