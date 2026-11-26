import QtQuick
import QtQuick.Controls

// Cabeçalho do bloco na faixa: nome (duplo clique renomeia), horário calculado e hora
// marcada. Horário em amarelo: o que vem antes passa da hora marcada.
Row {
    id: header

    property int blockId: 0
    property string name
    property string time
    property string fixedTime
    property bool late: false

    spacing: 8

    RundownInlineEdit {
        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(implicitWidth, Math.max(0, header.width - clock.width - header.spacing
                                                - (timeLabel.visible ? timeLabel.width + header.spacing : 0)))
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
        visible: header.width > 90
        text: header.time
        color: header.late ? Theme.warningText : Theme.textSecondary
        font.family: Theme.mono
        font.pixelSize: 11

        HoverHandler { id: timeHover }
        ToolTip.visible: header.late && timeHover.hovered
        ToolTip.delay: 300
        ToolTip.text: qsTr("O que vem antes passa da hora marcada deste bloco")
    }

    RundownBlockClock {
        id: clock
        anchors.verticalCenter: parent.verticalCenter
        blockId: header.blockId
        blockName: header.name
        fixedTime: header.fixedTime
    }
}
