pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import TakeUi

// "Adicionar input › Hinário": configuração de apresentação, apresentação (a mesma dos outros
// inputs Hinário ou nova) e, se quiser, o primeiro hino. Tudo vai em settings.state.
ColumnLayout {
    id: root

    required property InputDraftState form
    required property int inputId
    required property var controller
    readonly property var account: controller.account
    readonly property var browser: controller.browser
    readonly property var values: form.setting("state", {})

    spacing: 20

    function setState(key, value) {
        const copy = Object.assign({}, form.setting("state", {}))
        copy[key] = value
        form.setSetting("state", copy)
    }

    function defaultSetting() {
        const list = account.settings
        for (let i = 0; i < list.length; ++i) {
            if (list[i].isDefault)
                return list[i].id
        }
        return list.length > 0 ? list[0].id : 0
    }

    // Sem escolha, vale a configuração padrão da conta (o plugin trata 0 como "a padrão").
    Component.onCompleted: browser.query = ""

    LoginCard {
        Layout.fillWidth: true
        visible: !root.account.signedIn
        account: root.account
    }

    FormSection {
        Layout.fillWidth: true
        title: qsTr("Configuração de apresentação")

        SettingChoice {
            Layout.fillWidth: true
            settings: root.account.settings
            current: root.values.setting || root.defaultSetting()
            onChosen: settingId => root.setState("setting", settingId)
        }
    }

    FormSection {
        Layout.fillWidth: true
        title: qsTr("Apresentação")

        TButton {
            Layout.fillWidth: true
            implicitHeight: 52
            alignLeft: true
            text: qsTr("A mesma dos outros inputs Hinário (recomendado)")
            subtitle: qsTr("Avançam juntos: o telão e a câmera mostram a mesma estrofe.")
            fill: (root.values.presentation || "main") === "main" ? Theme.selected : Theme.button
            stroke: (root.values.presentation || "main") === "main" ? Theme.accent : Theme.fieldBorder
            onClicked: root.setState("presentation", "main")
        }
        TButton {
            Layout.fillWidth: true
            implicitHeight: 52
            alignLeft: true
            text: qsTr("Nova apresentação")
            subtitle: qsTr("Outro hino ao mesmo tempo, com fila própria (ex.: dois palcos).")
            fill: (root.values.presentation || "main") !== "main" ? Theme.selected : Theme.button
            stroke: (root.values.presentation || "main") !== "main" ? Theme.accent : Theme.fieldBorder
            onClicked: root.setState("presentation", "p-" + Date.now())
        }
    }

    FormSection {
        Layout.fillWidth: true
        title: qsTr("Primeiro hino (opcional)")

        TTextField {
            Layout.fillWidth: true
            placeholderText: qsTr("Buscar por número ou título")
            text: root.browser.query
            onTextEdited: root.browser.query = text
        }

        Repeater {
            model: root.browser.results.slice(0, 6)

            TButton {
                required property var modelData
                readonly property bool selected: modelData.id === (root.values.firstHymn || 0)
                Layout.fillWidth: true
                implicitHeight: 40
                alignLeft: true
                text: qsTr("%1 · %2").arg(modelData.number).arg(modelData.name)
                subtitle: modelData.hymnalName
                fill: selected ? Theme.selected : Theme.button
                stroke: selected ? Theme.accent : Theme.fieldBorder
                onClicked: root.setState("firstHymn", selected ? 0 : modelData.id)
            }
        }
    }
}
