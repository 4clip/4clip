import QtQuick
import QtQuick.Layouts

// "Destino" do diálogo Novo webhook (mockup WebhookNew): nome, método e URL.
FormSection {
    id: section

    required property WebhookDraftState form
    readonly property int methodWidth: 100

    title: qsTr("Destino")

    function focusName() {
        nameField.forceActiveFocus()
    }

    // Grade 1fr/2fr do mockup: um terço para o nome, o resto para método e URL. Posições
    // calculadas da largura da linha, para o texto digitado não mudar a divisão.
    Item {
        id: line

        readonly property int gap: 12
        readonly property real third: (width - 2 * gap) / 3

        Layout.fillWidth: true
        implicitHeight: Math.max(nameForm.implicitHeight, urlForm.implicitHeight)

        FormField {
            id: nameForm
            width: line.third
            label: qsTr("Nome")
            info: qsTr("Só para você reconhecer na lista.")

            TTextField {
                id: nameField
                Layout.fillWidth: true
                implicitHeight: 38
                text: section.form.value("name", "")
                placeholderText: qsTr("Ex.: Painel da igreja")
                Accessible.name: qsTr("Nome do webhook")
                onTextEdited: section.form.set("name", text)
            }
        }

        FormField {
            id: methodForm
            x: line.third + line.gap
            width: section.methodWidth
            label: qsTr("Método")

            TComboBox {
                Layout.fillWidth: true
                implicitHeight: 38
                model: [{ id: "POST", name: "POST" }, { id: "PUT", name: "PUT" }]
                currentIndex: count > 0 ? indexOfValue(section.form.value("method", "POST")) : -1
                Accessible.name: qsTr("Método HTTP")
                onActivated: index => section.form.set("method", valueAt(index))
            }
        }

        FormField {
            id: urlForm
            x: methodForm.x + methodForm.width + 8
            width: line.width - x
            label: qsTr("URL de destino")
            info: qsTr("Use https:// sempre que possível. Endereços da rede local (192.168.x.x) também funcionam.")

            TTextField {
                Layout.fillWidth: true
                implicitHeight: 38
                mono: true
                font.pixelSize: 12
                text: section.form.value("url", "")
                placeholderText: qsTr("https://seu-servidor/webhooks/fourclip")
                inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase
                Accessible.name: qsTr("URL de destino")
                onTextEdited: section.form.set("url", text)
            }
        }
    }
}
