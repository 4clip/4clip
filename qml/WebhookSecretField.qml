import QtQuick
import QtQuick.Layouts

// "Segurança" do diálogo Novo webhook: segredo HMAC mascarado, com Mostrar, Copiar e Gerar novo.
// Ao editar, o segredo atual só sai do cofre (App.webhooks.secret) ao mostrar ou copiar; "Gerar
// novo" troca só no rascunho e vale ao salvar.
FormSection {
    id: section

    required property WebhookDraftState form
    property bool revealed: false

    readonly property string draftSecret: form.value("secret", "")
    readonly property int maskLength: 24

    title: qsTr("Segurança")

    function currentSecret() {
        if (draftSecret.length > 0 || !form.editing)
            return draftSecret
        return App.webhooks.secret(form.webhookId)
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: body.implicitHeight + 28
        radius: Theme.radiusCard
        color: Theme.card
        border.color: Theme.cardBorder

        ColumnLayout {
            id: body
            x: 14
            y: 14
            width: parent.width - 28
            spacing: 8

            Text {
                text: qsTr("Segredo de assinatura (HMAC-SHA256)")
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }
            Text {
                Layout.fillWidth: true
                text: qsTr("Cada envio leva o cabeçalho %1. Seu servidor usa este segredo para conferir que a mensagem veio mesmo do 4clip.")
                      .arg("<font face=\"%1\" color=\"%2\">X-4clip-Signature</font>".arg(Theme.mono).arg(Theme.textButton))
                textFormat: Text.StyledText
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                TTextField {
                    Layout.fillWidth: true
                    implicitHeight: 38
                    mono: true
                    readOnly: true
                    text: section.revealed ? section.currentSecret() : "whsec_" + "•".repeat(section.maskLength)
                    Accessible.name: qsTr("Segredo")
                }
                TButton {
                    implicitHeight: 38
                    text: section.revealed ? qsTr("Ocultar") : qsTr("Mostrar")
                    Accessible.name: section.revealed ? qsTr("Ocultar segredo") : qsTr("Mostrar segredo")
                    onClicked: section.revealed = !section.revealed
                }
                CopyButton {
                    implicitHeight: 38
                    what: qsTr("segredo")
                    textToCopy: () => section.currentSecret()
                }
                TButton {
                    implicitHeight: 38
                    text: qsTr("Gerar novo")
                    Accessible.name: qsTr("Gerar novo segredo")
                    onClicked: {
                        section.form.set("secret", App.webhooks.generateSecret())
                        section.revealed = true
                    }
                }
            }
        }
    }
}
