import QtQuick
import QtQuick.Controls
import DiscordOverlay

// Placeholder; the real settings window replaces this.
ApplicationWindow {
    width: 720
    height: 520
    title: qsTr("Discord Overlay Settings")
    Label {
        anchors.centerIn: parent
        text: "Settings"
    }
}
