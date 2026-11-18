import QtQuick

// Cabeçalho do bloco na faixa: nome (duplo clique renomeia) e horário calculado.
Row {
    id: header

    property int blockId: 0
    property string name
    property string time

    spacing: 8

    RundownInlineEdit {
        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(implicitWidth, Math.max(0, header.width - (timeLabel.visible ? timeLabel.width + header.spacing : 0)))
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
        color: Theme.textSecondary
        font.family: Theme.mono
        font.pixelSize: 11
    }
}
