// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import DroxidAfterimage

// The overlay scene. The window is exactly as large as this item, and is
// unmapped while it is 0x0.
//
// Normally the item is as large as its content (the tiles) and the window
// system keeps it in its screen corner. In edit mode it covers the whole
// screen instead, so the tiles can be dragged anywhere; the result is written
// back to the settings as "corner plus distance".
Item {
    id: root

    readonly property bool editing: Overlay.editMode && Overlay.editArea.width > 0

    // Positioners compute their size during polish, which only runs for a
    // mapped window; the window is unmapped at 0x0, so the layout is plain
    // arithmetic here.
    readonly property int tileCount: Overlay.tiles.count
    readonly property int perRow: Settings.layout.columns
    readonly property int cols: Math.max(1, Math.min(perRow, tileCount))
    readonly property int rows: Math.ceil(tileCount / perRow)
    readonly property int tileWidth: Settings.layout.tileWidth
    readonly property int tileHeight: Math.round(tileWidth * 9 / 16)
    readonly property int spacing: Settings.layout.spacing
    readonly property int gridWidth: tileCount > 0 ? cols * tileWidth + (cols - 1) * spacing : 0
    readonly property int gridHeight: tileCount > 0 ? rows * tileHeight + (rows - 1) * spacing : 0
    readonly property int statusHeight: statusPill.visible ? statusPill.height : 0
    readonly property int gridTop: statusHeight > 0 && gridHeight > 0 ? statusHeight + spacing : statusHeight
    readonly property int contentWidth: Math.max(gridWidth, statusPill.visible ? statusPill.width : 0)
    readonly property int contentHeight: gridTop + gridHeight

    width: editing ? Overlay.editArea.width : contentWidth
    height: editing ? Overlay.editArea.height : contentHeight

    // ---- edit mode state -------------------------------------------------
    // While editing, the content hangs on one of its corners (the "anchor"),
    // like it does on a screen corner normally, so tiles that appear or grow
    // extend away from it.
    property point anchor
    property bool anchorLeft: true
    property bool anchorTop: true
    property point dragStartAnchor
    property int resizeStartWidth

    readonly property real contentX: anchorLeft ? anchor.x : anchor.x - contentWidth
    readonly property real contentY: anchorTop ? anchor.y : anchor.y - contentHeight

    function beginEdit() {
        const corner = Settings.layout.corner
        anchorLeft = corner === LayoutSettings.TopLeft || corner === LayoutSettings.BottomLeft
        anchorTop = corner === LayoutSettings.TopLeft || corner === LayoutSettings.TopRight
        anchor = Qt.point(anchorLeft ? Settings.layout.marginX : Overlay.editArea.width - Settings.layout.marginX,
                          anchorTop ? Settings.layout.marginY : Overlay.editArea.height - Settings.layout.marginY)
        forceActiveFocus()
    }

    // Keeps the content on the screen.
    function clamped(point) {
        const maxX = Math.max(0, Overlay.editArea.width - contentWidth)
        const maxY = Math.max(0, Overlay.editArea.height - contentHeight)
        const x = Math.max(0, Math.min(maxX, anchorLeft ? point.x : point.x - contentWidth))
        const y = Math.max(0, Math.min(maxY, anchorTop ? point.y : point.y - contentHeight))
        return Qt.point(anchorLeft ? x : x + contentWidth, anchorTop ? y : y + contentHeight)
    }

    // Writes the current position to the settings and hangs the content on
    // the screen corner it is now nearest to.
    function commitPosition() {
        if (contentWidth <= 0 || contentHeight <= 0)
            return
        const x = contentX, y = contentY
        Settings.layout.placeAt(Qt.rect(x, y, contentWidth, contentHeight), Overlay.editArea)
        const left = x + contentWidth / 2 < Overlay.editArea.width / 2
        const top = y + contentHeight / 2 < Overlay.editArea.height / 2
        anchor = Qt.point(left ? x : x + contentWidth, top ? y : y + contentHeight)
        anchorLeft = left
        anchorTop = top
    }

    function resizeTo(translation) {
        const outwardX = anchorLeft ? translation.x : -translation.x
        const outwardY = anchorTop ? translation.y : -translation.y
        const delta = Math.max(outwardX, outwardY * 16 / 9)
        // Never grow beyond what still fits on the screen.
        const fitWidth = (Overlay.editArea.width - (cols - 1) * spacing) / cols
        const fitHeight = ((Overlay.editArea.height - gridTop - (rows - 1) * spacing) / Math.max(1, rows)) * 16 / 9
        Settings.layout.tileWidth = Math.round(Math.min(resizeStartWidth + delta / cols, fitWidth, fitHeight))
    }

    onEditingChanged: {
        if (editing)
            beginEdit()
        else
            commitPosition()
    }
    Component.onCompleted: if (editing) beginEdit()

    Keys.onEscapePressed: Overlay.editMode = false
    Keys.onReturnPressed: Overlay.editMode = false
    Keys.onEnterPressed: Overlay.editMode = false

    // ---- content ---------------------------------------------------------
    Rectangle {
        anchors.fill: parent
        visible: root.editing
        color: "#73000000"
    }

    Item {
        id: content
        objectName: "content"
        x: root.editing ? root.contentX : 0
        y: root.editing ? root.contentY : 0
        width: root.contentWidth
        height: root.contentHeight

        Rectangle {
            id: statusPill
            visible: Overlay.statusText !== ""
            width: Math.min(statusLabel.implicitWidth + 24, Math.max(root.tileWidth, root.gridWidth))
            height: statusLabel.implicitHeight + 12
            radius: height / 2
            color: "#d9202225"
            border.color: "#f0b232"
            border.width: 1

            Text {
                id: statusLabel
                anchors.centerIn: parent
                width: Math.min(implicitWidth, Math.max(root.tileWidth, root.gridWidth) - 24)
                text: Overlay.statusText
                textFormat: Text.PlainText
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
                x: (index % root.perRow) * (root.tileWidth + root.spacing)
                y: root.gridTop + Math.floor(index / root.perRow) * (root.tileHeight + root.spacing)
            }
        }
    }

    Loader {
        anchors.fill: parent
        active: root.editing
        sourceComponent: EditChrome {
            contentRect: Qt.rect(root.contentX, root.contentY, root.contentWidth, root.contentHeight)
            handleLeft: !root.anchorLeft
            handleTop: !root.anchorTop
            tilesPerRow: root.perRow

            onMoveStarted: root.dragStartAnchor = root.anchor
            onMoved: translation => root.anchor = root.clamped(Qt.point(root.dragStartAnchor.x + translation.x,
                                                                         root.dragStartAnchor.y + translation.y))
            onMoveFinished: root.commitPosition()
            onResizeStarted: root.resizeStartWidth = root.tileWidth
            onResized: translation => root.resizeTo(translation)
            onResizeFinished: root.anchor = root.clamped(root.anchor)
            onTilesPerRowRequested: count => Settings.layout.columns = count
            onSettingsRequested: App.openSettings()
            onDone: Overlay.editMode = false
        }
    }
}
