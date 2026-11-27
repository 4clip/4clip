import QtQuick
import QtQuick.Layouts

// Campo de hora ou de duração das janelas de edição da Programação. Enter ou sair do campo
// grava: `commit(texto)` devolve false para texto inválido, e o campo volta ao valor gravado
// com o aviso `invalidText` embaixo. Vazio também é um valor (tira a hora ou o limite).
FormField {
    id: root

    property string value
    property string placeholder
    property string invalidText
    // function(text: string): bool — o controlador valida e grava.
    property var commit: null
    property bool rejected: false

    status: rejected ? invalidText : ""
    statusIsWarning: rejected

    TTextField {
        id: field
        Layout.fillWidth: true
        mono: true
        text: root.value
        placeholderText: root.placeholder
        Accessible.name: root.label
        onEditingFinished: {
            if (field.text === root.value) {
                root.rejected = false
                return
            }
            root.rejected = !root.commit(field.text)
            field.text = Qt.binding(() => root.value)
        }
    }
}
