import QtQuick
import QtQuick.Layouts

import FourclipUi

// Configurações › Webhooks (design/mockup/Webhooks): webhooks cadastrados, entregas recentes do
// escolhido e o diálogo Novo/Editar (WebhookDialog). Vale para este computador, não para o preset.
ColumnLayout {
    id: page

    readonly property WebhookController webhooks: App.webhooks

    spacing: 16

    function openNew() {
        editor.openForNew()
    }

    function openEdit(id) {
        editor.openForEdit(id)
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 16

        SettingsPageHeader {
            Layout.fillWidth: true
            title: qsTr("Webhooks")
            description: qsTr("O 4clip avisa outros sistemas quando algo acontece (transmissão começou, câmera entrou no ar, preset aberto) enviando um POST com JSON para o endereço que você cadastrar.")
        }
        TButton {
            Layout.alignment: Qt.AlignTop
            implicitHeight: 40
            leftPadding: 16
            rightPadding: 16
            fill: Theme.primary
            stroke: Theme.primary
            ink: Theme.textOnPrimary
            text: qsTr("+ Novo webhook")
            onClicked: page.openNew()
        }
    }

    Rectangle {
        Layout.fillWidth: true
        visible: page.webhooks.hooks.count === 0
        implicitHeight: emptyText.implicitHeight + 48
        radius: Theme.radiusCard
        color: Theme.card
        border.color: Theme.cardBorder

        Text {
            id: emptyText
            anchors.centerIn: parent
            width: parent.width - 48
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Nenhum webhook cadastrado. Use “Novo webhook” para avisar um painel, um bot ou outro sistema da igreja quando algo acontecer no 4clip.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }
    }

    WebhookList {
        Layout.fillWidth: true
        visible: page.webhooks.hooks.count > 0
        webhooks: page.webhooks
    }

    WebhookDeliveriesCard {
        Layout.fillWidth: true
        visible: page.webhooks.selectedId.length > 0
        webhooks: page.webhooks
        onEditRequested: id => editor.openForEdit(id)
        onRemoveRequested: id => {
            confirmRemove.webhookId = id
            confirmRemove.open()
        }
    }

    WebhookDialog { id: editor }

    ConfirmDialog {
        id: confirmRemove
        property string webhookId
        title: qsTr("Excluir o webhook %1?").arg(page.webhooks.nameOf(webhookId))
        message: qsTr("O segredo e o histórico de entregas também são apagados. Gatilhos que usam este webhook deixam de enviar.")
        confirmText: qsTr("Excluir")
        onConfirmed: page.webhooks.remove(webhookId)
    }
}
