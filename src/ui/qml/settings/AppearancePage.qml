// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DroxidAfterimage

SettingsPage {
    title: qsTr("Appearance")
    intro: qsTr("Adjust how the tiles look so they blend in with what you are doing.")
    group: Settings.appearance

    SectionHeader { text: qsTr("Tiles") }

    SettingRow {
        title: qsTr("Opacity")
        description: qsTr("How see-through the tiles are. Lower it to keep an eye on what is behind them.")
        ValueSlider {
            from: 0.1
            to: 1
            stepSize: 0.01
            value: Settings.appearance.opacity
            format: v => qsTr("%1 %").arg(Math.round(v * 100))
            onMoved: v => Settings.appearance.opacity = v
        }
    }
    SettingRow {
        title: qsTr("Rounded corners")
        description: qsTr("How round the tile corners are. 0 gives sharp corners.")
        ValueSlider {
            from: 0
            to: 48
            stepSize: 1
            value: Settings.appearance.cornerRadius
            format: v => qsTr("%1 px").arg(Math.round(v))
            onMoved: v => Settings.appearance.cornerRadius = v
        }
    }
    SettingRow {
        title: qsTr("Tile background")
        description: qsTr("Colour behind a person's picture when their camera is off.")
        ColorChoice {
            value: Settings.appearance.tileColor
            presets: ["#2b2d31", "#1e1f22", "#000000", "#404249", "#1f2a44", "#2e2340", "#1f3a2e"]
            dialogTitle: qsTr("Tile background colour")
            onPicked: color => Settings.appearance.tileColor = color
        }
    }

    SectionHeader { text: qsTr("Names and icons") }

    SettingRow {
        title: qsTr("Show names")
        description: qsTr("Display each person's name at the bottom of their tile.")
        Switch {
            checked: Settings.appearance.showNames
            onToggled: Settings.appearance.showNames = checked
        }
    }
    SettingRow {
        title: qsTr("Name size")
        description: qsTr("Text size of the names.")
        enabled: Settings.appearance.showNames
        ValueSlider {
            from: 8
            to: 32
            stepSize: 1
            value: Settings.appearance.nameSize
            format: v => qsTr("%1 px").arg(Math.round(v))
            onMoved: v => Settings.appearance.nameSize = v
        }
    }
    SettingRow {
        title: qsTr("Status icons")
        description: qsTr("Show a small icon on tiles of people who are muted or deafened.")
        Switch {
            checked: Settings.appearance.showStatusIcons
            onToggled: Settings.appearance.showStatusIcons = checked
        }
    }

    SectionHeader { text: qsTr("Speaking indicator") }

    SettingRow {
        title: qsTr("Border colour")
        description: qsTr("The outline around whoever is talking.")
        enabled: Settings.appearance.speakingBorderWidth > 0
        ColorChoice {
            value: Settings.appearance.speakingColor
            presets: ["#23a55a", "#3ba7ff", "#f0b232", "#f23f43", "#eb459e", "#9b84ee", "#ffffff"]
            dialogTitle: qsTr("Speaking border colour")
            onPicked: color => Settings.appearance.speakingColor = color
        }
    }
    SettingRow {
        title: qsTr("Border thickness")
        description: qsTr("Set it to 0 to hide the border completely.")
        ValueSlider {
            from: 0
            to: 12
            stepSize: 1
            value: Settings.appearance.speakingBorderWidth
            format: v => qsTr("%1 px").arg(Math.round(v))
            onMoved: v => Settings.appearance.speakingBorderWidth = v
        }
    }
}
