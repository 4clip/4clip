import QtQuick
import QtQuick.Layouts

// Campo de formulário: rótulo (com dica no ícone "i"), controle e, se preciso, uma
// linha de estado embaixo.
//   info   explicação do campo; aparece no InfoTip ao passar o mouse.
//   status estado que o operador precisa ver sem procurar (erro, nada encontrado, contagem).
ColumnLayout {
    id: field

    property string label
    property string info: ""
    property string status: ""
    property bool statusIsWarning: false
    default property alias content: holder.data

    spacing: 6

    RowLayout {
        spacing: 6

        Text {
            text: field.label
            color: Theme.textButton
            font.family: Theme.sans
            font.pixelSize: 12
            font.weight: Font.DemiBold
        }

        InfoTip {
            visible: field.info.length > 0
            text: field.info
        }
    }

    // Os controles de dentro usam Layout.fillWidth: true para ocupar a largura do campo.
    ColumnLayout {
        id: holder
        Layout.fillWidth: true
        spacing: 6
    }

    Text {
        visible: field.status.length > 0
        Layout.fillWidth: true
        text: field.status
        color: field.statusIsWarning ? Theme.warning : Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }
}
