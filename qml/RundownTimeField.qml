import QtQuick
import QtQuick.Layouts

// Campo de hora ou de duração das janelas de edição da Programação. Só aceita números e ":"
// (letras nem entram); Enter ou sair do campo grava: `commit(texto)` devolve false para um valor
// fora do relógio, e o campo volta ao valor gravado com o aviso `invalidText` embaixo. Vazio
// também é um valor (tira a hora ou o limite).
FormField {
    id: root

    enum Format { Clock, Duration }

    property string value
    property string placeholder
    property string invalidText
    // Clock: hora do dia ("19:30", "1930"). Duration: minutos e segundos ("4:30", "1:02:03", "5").
    property int format: RundownTimeField.Format.Clock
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
        inputMethodHints: Qt.ImhPreferNumbers
        maximumLength: root.format === RundownTimeField.Format.Clock ? 5 : 8
        validator: RegularExpressionValidator {
            regularExpression: root.format === RundownTimeField.Format.Clock
                               ? /^(\d{0,4}|\d{1,2}:\d{0,2})$/
                               : /^\d{0,3}(:\d{0,2}){0,2}$/
        }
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
