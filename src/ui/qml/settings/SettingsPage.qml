// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// A scrollable page with a title, a one-sentence intro and a "Reset this page"
// action that is enabled while `group` differs from its defaults.
ScrollView {
    id: page

    property string title
    property string intro
    // A settings group offering isModified() / resetToDefaults(), or null.
    property var group: null
    default property alias content: body.data
    property bool modified: false

    contentWidth: availableWidth
    clip: true

    Connections {
        target: page.group
        function onChanged() { page.modified = page.group.isModified() }
    }
    onGroupChanged: modified = group ? group.isModified() : false

    Item {
        width: page.availableWidth
        implicitHeight: column.implicitHeight + 48

        ColumnLayout {
            id: column
            x: 24
            y: 24
            // Wide windows would push the controls far away from their labels.
            width: Math.min(parent.width - 48, 720)
            spacing: 0

            RowLayout {
                Layout.fillWidth: true
                spacing: 16

                Label {
                    Layout.fillWidth: true
                    text: page.title
                    font.pixelSize: Math.round(Qt.application.font.pixelSize * 1.6)
                    font.bold: true
                    elide: Text.ElideRight
                }
                Button {
                    // Stays in the layout without a group so all pages share a header height.
                    opacity: page.group ? 1 : 0
                    flat: true
                    text: qsTr("Reset this page")
                    icon.name: "edit-undo"
                    enabled: page.group !== null && page.modified
                    onClicked: page.group.resetToDefaults()
                }
            }
            Label {
                Layout.fillWidth: true
                Layout.topMargin: 4
                text: page.intro
                wrapMode: Text.WordWrap
                color: Qt.alpha(palette.windowText, 0.65)
            }
            ColumnLayout {
                id: body
                Layout.fillWidth: true
                spacing: 0
            }
        }
    }
}
