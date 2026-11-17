import QtQuick
import QtQuick.Layouts

// Campo de formulário: rótulo em cima, controle no meio, dica embaixo.
ColumnLayout {
    id: field

    property string label
    property string hint: ""
    default property alias content: holder.data

    spacing: 6

    Text {
        text: field.label
        color: Theme.textButton
        font.family: Theme.sans
        font.pixelSize: 12
        font.weight: Font.DemiBold
    }

    // Os controles de dentro usam Layout.fillWidth: true para ocupar a largura do campo.
    ColumnLayout {
        id: holder
        Layout.fillWidth: true
        spacing: 6
    }

    Text {
        visible: field.hint.length > 0
        Layout.fillWidth: true
        text: field.hint
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }
}
