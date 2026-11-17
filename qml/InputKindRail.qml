pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Trilho de tipos do diálogo "Adicionar input", agrupado por categoria como no mockup.
// Tipos ainda indisponíveis aparecem esmaecidos, mas podem ser abertos para ver o motivo.
Rectangle {
    id: rail

    property int currentKind: -1
    signal kindChosen(int kind)

    color: Theme.frame

    Flickable {
        anchors.fill: parent
        anchors.margins: 10
        contentHeight: column.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}

        Column {
            id: column
            width: parent.width
            spacing: 2

            Repeater {
                model: App.inputLibrary.kinds

                delegate: Column {
                    id: entry

                    required property var modelData
                    required property int index
                    readonly property bool startsCategory: index === 0
                        || App.inputLibrary.kinds[index - 1].category !== modelData.category
                    readonly property bool current: rail.currentKind === modelData.kind

                    width: column.width
                    spacing: 2

                    Text {
                        visible: entry.startsCategory
                        topPadding: entry.index === 0 ? 4 : 14
                        bottomPadding: 6
                        leftPadding: 8
                        text: entry.modelData.category.toUpperCase()
                        color: Theme.textSecondary
                        font.family: Theme.sans
                        font.pixelSize: 11
                        font.weight: Font.Bold
                        font.letterSpacing: 1.2
                    }

                    TButton {
                        width: parent.width
                        implicitHeight: 36
                        alignLeft: true
                        leftPadding: 10
                        textSize: 13
                        text: entry.modelData.name
                        subtitle: entry.modelData.available ? "" : qsTr("em breve")
                        fill: entry.current ? Theme.selected : "transparent"
                        stroke: entry.current ? Theme.accent : "transparent"
                        ink: entry.current ? "#FFFFFF" : (entry.modelData.available ? Theme.textButton : Theme.textTertiary)
                        onClicked: rail.kindChosen(entry.modelData.kind)
                    }
                }
            }
        }
    }
}
