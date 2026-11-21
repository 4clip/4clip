import QtQuick
import QtQuick.Layouts

// Escolha da cor do program (espaço ou faixa) em Configurações › Vídeo e saída. Mostra o valor
// que o motor confirmou (a troca pode ser recusada) e só avisa a escolha: quem usa chama o
// controlador em onChosen.
FormField {
    id: field

    property var choices: []    // [{id, name, enabled}]; enabled: false aparece apagada
    property string current: "" // id em vigor

    signal chosen(string value)

    Layout.fillWidth: true
    Layout.preferredWidth: 1
    Layout.alignment: Qt.AlignTop

    TComboBox {
        id: box
        Layout.fillWidth: true
        model: field.choices
        enabledRole: "enabled"
        currentIndex: shownIndex()
        Accessible.name: field.label
        onActivated: index => {
            field.chosen(box.valueAt(index))
            box.currentIndex = Qt.binding(box.shownIndex)
        }

        // Depende de count: a lista chega depois do primeiro cálculo.
        function shownIndex(): int {
            return count > 0 ? indexOfValue(field.current) : -1
        }
    }
}
