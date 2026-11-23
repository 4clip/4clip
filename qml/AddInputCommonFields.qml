import QtQuick
import QtQuick.Layouts

// Opções do diálogo "Adicionar input" que valem para todos os tipos: nome, aba da grade e
// "Mandar direto para o preview" (o InputsController::add manda, se ligado).
ColumnLayout {
    id: common

    required property InputDraftState form
    // O campo do nome, para o tour apontar.
    readonly property alias nameField: nameInput

    spacing: 16

    FormField {
        Layout.fillWidth: true
        label: qsTr("Nome do input")
        info: qsTr("Aparece na grade e no controle remoto.")
        TTextField {
            id: nameInput
            Layout.fillWidth: true
            text: common.form.value("name", "")
            onTextEdited: common.form.set("name", text)
        }
    }

    FormField {
        Layout.fillWidth: true
        label: qsTr("Adicionar à aba")
        TComboBox {
            Layout.fillWidth: true
            model: [{ id: "", name: qsTr("Só em Todos") }].concat(App.groups.options)
            currentIndex: count > 0 ? indexOfValue((common.form.value("groups", [])[0]) || "") : -1
            onActivated: common.form.set("groups", currentValue ? [currentValue] : [])
        }
    }

    TSwitchRow {
        Layout.fillWidth: true
        title: qsTr("Mandar direto para o preview")
        info: qsTr("Fica pronto para o próximo corte.")
        // No passo do título do tour (newToPreview falso) fica travado desligado: com o título no
        // preview, o CUT do passo seguinte o poria no ar em vez da câmera.
        enabled: App.tour.newToPreview
        opacity: enabled ? 1 : 0.5
        checked: common.form.value("toPreview", true)
        onToggled: on => common.form.set("toPreview", on)
    }
}
