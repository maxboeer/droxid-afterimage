import QtQuick
import QtQuick.Shapes
import DiscordOverlay

Item {
    id: root

    // Positioners compute their size during polish, which only runs for a
    // mapped window; the window is unmapped at 0x0, so the layout is plain
    // arithmetic here.
    readonly property int tileCount: Overlay.tiles.count
    readonly property int cols: Math.max(1, Math.min(Settings.layout.columns, tileCount))
    readonly property int rows: Math.ceil(tileCount / Math.max(1, Settings.layout.columns))
    readonly property int tileHeight: Math.round(Settings.layout.tileWidth * 9 / 16)
    readonly property int gridWidth: tileCount > 0 ? cols * Settings.layout.tileWidth + (cols - 1) * Settings.layout.spacing : 0
    readonly property int gridHeight: tileCount > 0 ? rows * tileHeight + (rows - 1) * Settings.layout.spacing : 0
    readonly property int statusHeight: statusPill.visible ? statusPill.height : 0
    readonly property int gridTop: statusHeight > 0 && gridHeight > 0 ? statusHeight + Settings.layout.spacing : statusHeight

    width: Math.max(gridWidth, statusPill.visible ? statusPill.width : 0)
    height: gridTop + gridHeight

    Rectangle {
        id: statusPill
        visible: Overlay.statusText !== ""
        width: Math.min(statusLabel.implicitWidth + 24, Math.max(Settings.layout.tileWidth, root.gridWidth))
        height: statusLabel.implicitHeight + 12
        radius: height / 2
        color: "#d9202225"
        border.color: "#f0b232"
        border.width: 1

        Text {
            id: statusLabel
            anchors.centerIn: parent
            width: Math.min(implicitWidth, Math.max(Settings.layout.tileWidth, root.gridWidth) - 24)
            text: Overlay.statusText
            color: "white"
            font.pixelSize: 13
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
        }
    }

    Repeater {
        model: Overlay.tiles
        Tile {
            required property int index
            x: (index % Settings.layout.columns) * (Settings.layout.tileWidth + Settings.layout.spacing)
            y: root.gridTop + Math.floor(index / Settings.layout.columns) * (root.tileHeight + Settings.layout.spacing)
        }
    }

    Loader {
        anchors.fill: parent
        active: Overlay.editMode && root.width > 0 && root.height > 0
        sourceComponent: Shape {
            ShapePath {
                strokeColor: "#b0ffffff"
                strokeWidth: 1.5
                strokeStyle: ShapePath.DashLine
                dashPattern: [4, 4]
                fillColor: "transparent"
                startX: 1
                startY: 1
                PathLine { x: root.width - 1; y: 1 }
                PathLine { x: root.width - 1; y: root.height - 1 }
                PathLine { x: 1; y: root.height - 1 }
                PathLine { x: 1; y: 1 }
            }
        }
    }
}
