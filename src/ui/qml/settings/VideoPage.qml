// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DroxidAfterimage

SettingsPage {
    title: qsTr("Video")
    intro: qsTr("Trade picture smoothness and detail against the load on your computer.")
    group: Settings.video

    SectionHeader { text: qsTr("Picture") }

    SettingRow {
        title: qsTr("Frames per second")
        description: qsTr("How often the picture updates. 20 looks fluid enough for a conversation; raise it for smoother motion.")
        ValueSlider {
            from: 5
            to: 60
            stepSize: 1
            value: Settings.video.framesPerSecond
            format: v => qsTr("%1 fps").arg(Math.round(v))
            onMoved: v => Settings.video.framesPerSecond = v
        }
    }
    SettingRow {
        title: qsTr("Picture quality")
        description: qsTr("How strongly the picture is compressed. Lower values show visible blocks but are lighter to process.")
        ValueSlider {
            from: 0.3
            to: 1
            stepSize: 0.01
            value: Settings.video.quality
            format: v => qsTr("%1 %").arg(Math.round(v * 100))
            onMoved: v => Settings.video.quality = v
        }
    }
    SettingRow {
        title: qsTr("Sharpness")
        description: qsTr("Resolution relative to the tile size. 1.0× matches the tile; higher is crisper on high-resolution screens but costs noticeably more processing power.")
        ValueSlider {
            from: 0.5
            to: 2
            stepSize: 0.05
            value: Settings.video.resolutionScale
            format: v => qsTr("%1×").arg(v.toFixed(2).replace(/0$/, ""))
            onMoved: v => Settings.video.resolutionScale = v
        }
    }

    SectionHeader { text: qsTr("Behaviour") }

    SettingRow {
        title: qsTr("Keep video while Discord is hidden")
        description: qsTr("Discord normally stops receiving video 30 seconds after its window is hidden, for example behind a fullscreen game, which is exactly when you use the overlay. Keeping it on prevents that.")
        Switch {
            checked: Settings.video.keepVideoWhileHidden
            onToggled: Settings.video.keepVideoWhileHidden = checked
        }
    }

    Label {
        Layout.fillWidth: true
        Layout.topMargin: 24
        text: qsTr("Higher values use more CPU inside Discord.")
        wrapMode: Text.WordWrap
        font.italic: true
        color: Qt.alpha(palette.windowText, 0.65)
    }
}
