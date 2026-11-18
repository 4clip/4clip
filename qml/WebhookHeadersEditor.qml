pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// "Cabeçalhos extras" do diálogo Novo webhook: pares nome/valor (ex.: um token do seu sistema).
// O Repeater conta as linhas (e não os objetos do rascunho) para os campos não serem recriados
// e perderem o foco a cada tecla.
ColumnLayout {
    id: editor

    required property WebhookDraftState form
    readonly property int maxHeaders: App.webhooks.choices.maxHeaders

    spacing: 10

    RowLayout {
        spacing: 10

        Text {
            text: qsTr("Cabeçalhos extras").toUpperCase()
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.Bold
            font.letterSpacing: 1.2
        }
        Text {
            text: qsTr("Opcional · por exemplo, um token exigido pelo seu sistema")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
        }
    }

    Repeater {
        model: editor.form.headers.length

        RowLayout {
            id: row

            required property int index
            readonly property var header: editor.form.headers[index] || ({})

            Layout.fillWidth: true
            spacing: 8

            TTextField {
                Layout.preferredWidth: 220
                mono: true
                text: row.header.name || ""
                placeholderText: qsTr("Nome")
                Accessible.name: qsTr("Nome do cabeçalho %1").arg(row.index + 1)
                onTextEdited: editor.form.setHeader(row.index, "name", text)
            }
            TTextField {
                Layout.fillWidth: true
                mono: true
                text: row.header.value || ""
                placeholderText: qsTr("Valor")
                Accessible.name: qsTr("Valor do cabeçalho %1").arg(row.index + 1)
                onTextEdited: editor.form.setHeader(row.index, "value", text)
            }
            TButton {
                implicitWidth: 36
                implicitHeight: 36
                leftPadding: 0
                rightPadding: 0
                text: "×"
                textSize: 18
                ink: Theme.textButton
                Accessible.name: qsTr("Remover cabeçalho %1").arg(row.index + 1)
                onClicked: editor.form.removeHeader(row.index)
            }
        }
    }

    TButton {
        implicitHeight: 34
        textSize: 13
        enabled: editor.form.headers.length < editor.maxHeaders
        text: qsTr("+ Adicionar cabeçalho")
        fill: "transparent"
        stroke: Theme.cardBorder
        ink: Theme.textSecondary
        onClicked: editor.form.addHeader()
    }
}
