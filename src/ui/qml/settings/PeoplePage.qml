// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DroxidAfterimage

SettingsPage {
    title: qsTr("People")
    intro: qsTr("Decide who gets a tile in the overlay.")
    group: Settings.participants

    SectionHeader { text: qsTr("Who is shown") }

    SettingRow {
        title: qsTr("Show yourself")
        description: qsTr("Show a tile for yourself. Turn it off if you do not need to see yourself.")
        Switch {
            checked: Settings.participants.showSelf
            onToggled: Settings.participants.showSelf = checked
        }
    }
    SettingRow {
        title: qsTr("Show people without a camera")
        description: qsTr("Give everyone in the call a tile with their picture, so you can see who is talking. Turn it off to show only people who are sending video.")
        Switch {
            checked: Settings.participants.showWithoutVideo
            onToggled: Settings.participants.showWithoutVideo = checked
        }
    }
    SettingRow {
        title: qsTr("Show screen shares")
        description: qsTr("Include screen shares. Only shares you are currently watching in Discord can be shown.")
        Switch {
            checked: Settings.participants.showScreenShares
            onToggled: Settings.participants.showScreenShares = checked
        }
    }
}
