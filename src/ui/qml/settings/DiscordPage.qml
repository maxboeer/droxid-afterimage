// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DroxidAfterimage

SettingsPage {
    id: page

    title: qsTr("Discord")
    intro: qsTr("See whether the overlay is connected to Discord and prepare Discord for it.")

    property string error
    property bool changedSetup: false

    function apply(result) {
        error = result
        changedSetup = result.length === 0
    }

    readonly property color good: "#23a55a"
    readonly property color warning: "#f0b232"
    readonly property color bad: "#f23f43"
    readonly property color idle: "#80848e"

    SectionHeader { text: qsTr("Connection") }

    RowLayout {
        Layout.fillWidth: true
        Layout.topMargin: 12
        spacing: 12

        Rectangle {
            implicitWidth: 12
            implicitHeight: 12
            radius: 6
            color: {
                switch (App.connectionState) {
                case App.ConnectionState.Connected: return page.good
                case App.ConnectionState.Connecting: return page.warning
                case App.ConnectionState.NeedsAttention: return page.bad
                default: return page.idle
                }
            }
        }
        Label {
            Layout.fillWidth: true
            text: App.connectionText.length > 0 ? App.connectionText
              : App.connectionState === App.ConnectionState.Connected ? qsTr("Connected to Discord")
              : qsTr("Not connected")
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
        }
    }

    SectionHeader { text: qsTr("Setup") }

    Label {
        Layout.fillWidth: true
        Layout.topMargin: 8
        wrapMode: Text.WordWrap
        text: qsTr("Setup makes Discord start with a local debugging port, which lets the overlay read the video of your call. While Discord runs, any program and any user on this computer could use that port to control Discord. Running a script inside Discord goes against Discord's terms of service, like any other modification of the client.")
    }

    SettingRow {
        title: !App.discordFound ? qsTr("Discord was not found")
             : App.discordSetUp ? qsTr("Discord is set up")
             : qsTr("Discord is not set up")
        description: !App.discordFound ? qsTr("Install Discord first, then come back here.")
             : App.discordSetUp ? qsTr("Remove the setup to start Discord normally again.")
             : qsTr("Needed once. You will have to restart Discord afterwards.")
        Button {
            enabled: App.discordFound
            highlighted: !App.discordSetUp
            text: App.discordSetUp ? qsTr("Remove setup") : qsTr("Set up Discord")
            onClicked: page.apply(App.discordSetUp ? App.removeDiscordSetup() : App.setUpDiscord())
        }
    }

    Label {
        Layout.fillWidth: true
        visible: page.error.length > 0
        wrapMode: Text.WordWrap
        text: page.error
        textFormat: Text.PlainText
        color: page.bad
    }
    Label {
        Layout.fillWidth: true
        visible: page.changedSetup
        wrapMode: Text.WordWrap
        text: qsTr("Done. Quit Discord completely and start it again for this to take effect.")
        color: page.good
    }

    SectionHeader { text: qsTr("About") }

    SettingRow {
        title: qsTr("Droxid Afterimage %1").arg(App.version)
        description: qsTr("Overlay window technique: %1").arg(App.windowBackend)
    }
    SettingRow {
        title: qsTr("Reset all settings")
        description: qsTr("Restore all overlay settings on the other pages to their defaults. Start-up and the Discord setup are not changed.")
        Button {
            text: qsTr("Reset all settings…")
            icon.name: "edit-undo"
            onClicked: confirm.open()
        }
    }

    Dialog {
        id: confirm
        parent: page.Window.window ? page.Window.window.contentItem : null
        anchors.centerIn: parent
        modal: true
        title: qsTr("Reset all settings?")
        standardButtons: Dialog.Yes | Dialog.Cancel
        width: Math.min(380, parent ? parent.width - 48 : 380)
        onAccepted: Settings.resetAll()

        Label {
            // Not parent.width: the content item sizes itself from this label.
            width: confirm.availableWidth
            wrapMode: Text.WordWrap
            text: qsTr("All overlay settings return to their default values. This cannot be undone.")
        }
    }
}
