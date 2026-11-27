pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

// Cabeçalho do bloco na faixa: alça de arrastar (leva o bloco inteiro), nome (duplo clique
// renomeia), horário calculado, hora marcada e lápis que abre a janela do bloco (início, fim,
// avançar sozinho). Horário em amarelo: o que vem antes passa da hora marcada ou os itens
// passam da hora de fim.
Row {
    id: header

    property int blockId: 0
    property string name
    property string time
    property string fixedTime
    property string endTime
    property bool late: false
    property bool overrun: false

    signal editRequested
    signal gripDragStarted
    signal gripDragMoved(point scenePoint)
    signal gripDragFinished

    readonly property int fixedParts: grip.width + clock.width + edit.width + 3 * spacing

    spacing: 6

    // Alça: seis pontos, como nas listas que se arrastam.
    Item {
        id: grip
        anchors.verticalCenter: parent.verticalCenter
        width: 12
        height: 18
        Accessible.role: Accessible.Grip
        Accessible.name: qsTr("Arrastar o bloco %1").arg(header.name)

        Grid {
            anchors.centerIn: parent
            columns: 2
            spacing: 2
            Repeater {
                model: 6
                delegate: Rectangle {
                    width: 2.5
                    height: 2.5
                    radius: 1.25
                    color: gripHover.hovered || gripDrag.active ? Theme.accentText : Theme.textTertiary
                }
            }
        }
        HoverHandler {
            id: gripHover
            cursorShape: gripDrag.active ? Qt.ClosedHandCursor : Qt.OpenHandCursor
        }
        DragHandler {
            id: gripDrag
            target: null
            onActiveChanged: active ? header.gripDragStarted() : header.gripDragFinished()
            onCentroidChanged: if (active) header.gripDragMoved(centroid.scenePosition)
        }
        ToolTip.visible: gripHover.hovered && !gripDrag.active
        ToolTip.delay: 500
        ToolTip.text: qsTr("Arraste para mudar o bloco de lugar")
    }

    // O nome vem antes do horário: o horário só aparece se sobrar espaço depois dele.
    RundownInlineEdit {
        id: nameEdit
        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(implicitWidth, Math.max(0, header.width - header.fixedParts))
        text: header.name
        color: Theme.text
        pixelSize: 12
        weight: Font.DemiBold
        accessibleName: qsTr("Nome do bloco")
        onCommitted: value => App.rundown.renameBlock(header.blockId, value)
    }

    Text {
        id: timeLabel
        anchors.verticalCenter: parent.verticalCenter
        visible: header.width - header.fixedParts - nameEdit.width - header.spacing >= implicitWidth
        text: header.time
        color: header.late || header.overrun ? Theme.warningText : Theme.textSecondary
        font.family: Theme.mono
        font.pixelSize: 11

        HoverHandler { id: timeHover }
        ToolTip.visible: (header.late || header.overrun) && timeHover.hovered
        ToolTip.delay: 300
        ToolTip.text: header.late ? qsTr("O que vem antes passa da hora marcada deste bloco")
                                  : qsTr("Os itens deste bloco passam da hora de fim (%1)").arg(header.endTime)
    }

    RundownBlockClock {
        id: clock
        anchors.verticalCenter: parent.verticalCenter
        blockId: header.blockId
        blockName: header.name
        fixedTime: header.fixedTime
    }

    RundownEditButton {
        id: edit
        anchors.verticalCenter: parent.verticalCenter
        Accessible.name: qsTr("Editar o bloco %1: início, fim e avançar sozinho").arg(header.name)
        onClicked: header.editRequested()
    }
}
