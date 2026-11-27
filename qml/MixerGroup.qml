import QtQuick
import QtQuick.Layouts

// Grupo do mixer ("CANAIS", "INPUTS · 4"): o rótulo em cima, com um controle opcional ao lado
// (`header`), e as faixas lado a lado embaixo.
Column {
    id: group

    property string title
    property Component header: null
    default property alias strips: row.data

    spacing: 6

    Row {
        height: 20
        spacing: 6
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: group.title
            color: Theme.textTertiary
            font.family: Theme.sans
            font.pixelSize: 10
            font.weight: Font.Bold
            font.letterSpacing: 1.2
        }
        Loader {
            anchors.verticalCenter: parent.verticalCenter
            sourceComponent: group.header
        }
    }
    Row {
        id: row
        height: group.height - 26
        spacing: 6
    }
}
