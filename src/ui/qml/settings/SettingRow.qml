// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// One setting: label and explanation on the left, the control(s) on the right.
RowLayout {
    id: row

    property string title
    property string description
    default property alias control: holder.data

    Layout.fillWidth: true
    Layout.topMargin: 8
    Layout.bottomMargin: 4
    spacing: 24

    ColumnLayout {
        Layout.fillWidth: true
        Layout.alignment: Qt.AlignVCenter
        spacing: 2

        Label {
            Layout.fillWidth: true
            text: row.title
            wrapMode: Text.WordWrap
        }
        Label {
            Layout.fillWidth: true
            visible: text.length > 0
            text: row.description
            wrapMode: Text.WordWrap
            font.pixelSize: Math.round(Qt.application.font.pixelSize * 0.9)
            color: Qt.alpha(palette.windowText, 0.65)
        }
    }

    RowLayout {
        id: holder
        Layout.alignment: Qt.AlignVCenter | Qt.AlignRight
        spacing: 8
    }
}
