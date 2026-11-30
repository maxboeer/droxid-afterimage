// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DroxidAfterimage

ApplicationWindow {
    id: window

    width: 760
    height: 560
    minimumWidth: 640
    minimumHeight: 440
    visible: false
    title: qsTr("Droxid Afterimage Settings")
    color: palette.window

    readonly property var pages: [
        { name: qsTr("Position & size"), icon: "view-fullscreen" },
        { name: qsTr("Appearance"), icon: "preferences-desktop-theme" },
        { name: qsTr("People"), icon: "system-users" },
        { name: qsTr("Video"), icon: "camera-video" },
        { name: qsTr("Shortcuts & start-up"), icon: "preferences-desktop-keyboard-shortcuts" },
        { name: qsTr("Discord"), icon: "network-connect" }
    ]

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: 200
            color: palette.base

            ListView {
                id: nav
                anchors.fill: parent
                anchors.margins: 8
                spacing: 2
                clip: true
                model: window.pages
                currentIndex: 0
                keyNavigationEnabled: true

                delegate: ItemDelegate {
                    required property int index
                    required property var modelData
                    width: ListView.view.width
                    text: modelData.name
                    icon.name: modelData.icon
                    icon.width: 20
                    icon.height: 20
                    highlighted: ListView.isCurrentItem
                    onClicked: nav.currentIndex = index
                }
            }
        }

        Rectangle {
            Layout.fillHeight: true
            implicitWidth: 1
            color: Qt.alpha(palette.windowText, 0.15)
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: nav.currentIndex

            PositionPage {}
            AppearancePage {}
            PeoplePage {}
            VideoPage {}
            ShortcutsPage {}
            DiscordPage {}
        }
    }
}
