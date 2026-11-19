pragma ComponentBehavior: Bound

import QtQuick

// Os quadros do multiview no layout atual (2×2, 3×3, 1+7), em 16:9 dentro da área recebida.
Rectangle {
    id: grid

    property bool nativeVideo: false
    property bool selectable: false
    property int selectedIndex: -1
    signal picked(int index)

    readonly property int size: App.multiview.gridSize
    readonly property real gap: 4

    color: Theme.video
    radius: 8
    border.color: Theme.videoFrameBorder

    Item {
        id: area
        anchors.fill: parent
        anchors.margins: 4

        readonly property real cellWidth: (width - grid.gap * (grid.size - 1)) / grid.size
        readonly property real cellHeight: (height - grid.gap * (grid.size - 1)) / grid.size

        Repeater {
            model: App.multiview.cells

            MultiviewCell {
                required property int column
                required property int row
                required property int columnSpan
                required property int rowSpan

                x: column * (area.cellWidth + grid.gap)
                y: row * (area.cellHeight + grid.gap)
                width: columnSpan * area.cellWidth + (columnSpan - 1) * grid.gap
                height: rowSpan * area.cellHeight + (rowSpan - 1) * grid.gap
                nativeVideo: grid.nativeVideo
                selectable: grid.selectable
                selected: grid.selectable && index === grid.selectedIndex
                onPicked: grid.picked(index)
            }
        }
    }
}
