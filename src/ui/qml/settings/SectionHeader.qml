// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: header

    property alias text: label.text

    Layout.fillWidth: true
    Layout.topMargin: 16
    spacing: 4

    Label {
        id: label
        Layout.fillWidth: true
        font.bold: true
        font.capitalization: Font.AllUppercase
        font.pixelSize: Math.round(Qt.application.font.pixelSize * 0.85)
        font.letterSpacing: 0.8
        color: Qt.alpha(palette.windowText, 0.65)
        elide: Text.ElideRight
    }
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: 1
        color: Qt.alpha(palette.windowText, 0.15)
    }
}
