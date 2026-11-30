// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DroxidAfterimage

SettingsPage {
    id: page

    title: qsTr("Position & size")
    intro: qsTr("Choose where the overlay appears on your screen and how big the video tiles are.")
    group: Settings.layout

    readonly property var screens: {
        const known = App.screenNames
        const current = Settings.layout.screenName
        const list = [{ name: "", text: qsTr("Primary screen") }]
        for (const name of known)
            list.push({ name: name, text: App.describeScreen(name) })
        if (current.length > 0 && !known.includes(current))
            list.push({ name: current, text: qsTr("%1 (not connected)").arg(current) })
        return list
    }

    SectionHeader { text: qsTr("Placement") }

    SettingRow {
        title: qsTr("Screen")
        description: qsTr("The monitor the overlay is shown on. The primary screen follows your system settings.")
        ComboBox {
            Layout.preferredWidth: 240
            model: page.screens
            textRole: "text"
            currentIndex: page.screens.findIndex(s => s.name === Settings.layout.screenName)
            onActivated: index => Settings.layout.screenName = page.screens[index].name
        }
    }
    SettingRow {
        title: qsTr("Corner")
        description: qsTr("The screen corner the tiles stay anchored to. New tiles grow away from it.")
        CornerPicker {
            Layout.rightMargin: 6
            corner: Settings.layout.corner
            onPicked: corner => Settings.layout.corner = corner
        }
    }
    SettingRow {
        title: qsTr("Horizontal distance")
        description: qsTr("Space between the overlay and the left or right edge of the screen.")
        PixelSpinBox {
            from: 0
            to: 10000
            stepSize: 4
            value: Settings.layout.marginX
            onValueModified: Settings.layout.marginX = value
        }
    }
    SettingRow {
        title: qsTr("Vertical distance")
        description: qsTr("Space between the overlay and the top or bottom edge. Raise it to stay clear of panels and title bars.")
        PixelSpinBox {
            from: 0
            to: 10000
            stepSize: 4
            value: Settings.layout.marginY
            onValueModified: Settings.layout.marginY = value
        }
    }

    SectionHeader { text: qsTr("Tiles") }

    SettingRow {
        title: qsTr("Tile size")
        description: qsTr("Width of each video tile. Smaller tiles stay out of the way, larger ones are easier to read.")
        ValueSlider {
            from: Settings.layout.minTileWidth
            to: Settings.layout.maxTileWidth
            stepSize: 4
            value: Settings.layout.tileWidth
            format: v => qsTr("%1 px").arg(Math.round(v))
            onMoved: v => Settings.layout.tileWidth = v
        }
    }
    SettingRow {
        title: qsTr("Tiles per row")
        description: qsTr("How many tiles sit next to each other before a new row starts. 1 gives a vertical strip along the edge.")
        SpinBox {
            from: 1
            to: Settings.layout.maxColumns
            editable: true
            value: Settings.layout.columns
            onValueModified: Settings.layout.columns = value
        }
    }
    SettingRow {
        title: qsTr("Gap between tiles")
        description: qsTr("Empty space between neighbouring tiles.")
        ValueSlider {
            from: 0
            to: Settings.layout.maxSpacing
            stepSize: 1
            value: Settings.layout.spacing
            format: v => qsTr("%1 px").arg(Math.round(v))
            onMoved: v => Settings.layout.spacing = v
        }
    }

    SectionHeader { text: qsTr("Arrange with the mouse") }

    SettingRow {
        title: qsTr("Move and resize on screen")
        description: App.globalShortcutsAvailable && Settings.shortcuts.editLayout.length > 0
            ? qsTr("The overlay can then be dragged and resized directly on your screen. You can also press %1 at any time.")
                  .arg(App.shortcutText(Settings.shortcuts.editLayout))
            : qsTr("The overlay can then be dragged and resized directly on your screen.")
        Button {
            highlighted: true
            text: qsTr("Move and resize with the mouse…")
            icon.name: "transform-move"
            onClicked: Overlay.editMode = true
        }
    }
}
