import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

import FourclipUi

// "+ Novo token" (Permissões por token): pede o nome do aparelho, cria o token e mostra o
// token inteiro uma única vez, com Copiar. Depois de fechar, só aparece mascarado.
Popup {
    id: dialog

    required property ApiTokenRegistry registry
    // O token recém-criado; some ao fechar.
    property string secret: ""
    property bool failed: false

    modal: true
    dim: true
    padding: 20
    width: Math.min(480, (parent ? parent.width : 480) - 48)
    anchors.centerIn: Overlay.overlay
    closePolicy: Popup.CloseOnEscape

    function start() {
        secret = ""
        failed = false
        nameField.text = ""
        open()
    }

    function create() {
        const created = registry.create(nameField.text)
        failed = created.length === 0
        secret = created
    }

    onOpened: nameField.forceActiveFocus()
    onClosed: secret = ""

    ModalTracker { watched: dialog }
    Overlay.modal: Rectangle { color: Theme.scrim }

    background: Rectangle {
        radius: Theme.radiusWindow
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    contentItem: ColumnLayout {
        spacing: 14

        Text {
            Layout.fillWidth: true
            text: dialog.secret.length > 0 ? qsTr("Token criado") : qsTr("Novo token")
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 17
            font.weight: Font.DemiBold
        }
        Text {
            Layout.fillWidth: true
            text: dialog.secret.length > 0
                  ? qsTr("Copie agora e cole no aparelho. Este token não aparece de novo; se perder, revogue e crie outro.")
                  : qsTr("Um token para cada aparelho ou programa. Ele começa só com Leitura; marque o resto na tabela.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }

        FormField {
            Layout.fillWidth: true
            visible: dialog.secret.length === 0
            label: qsTr("Nome do aparelho")
            status: dialog.failed ? qsTr("Não foi possível guardar o token no cofre do sistema.") : ""
            statusIsWarning: true
            TTextField {
                id: nameField
                Layout.fillWidth: true
                maximumLength: dialog.registry.maxNameLength
                placeholderText: qsTr("Ex.: Stream Deck da mesa de som")
                onAccepted: if (text.trim().length > 0) dialog.create()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            visible: dialog.secret.length > 0
            spacing: 8
            TTextField {
                Layout.fillWidth: true
                implicitHeight: 38
                mono: true
                readOnly: true
                text: dialog.secret
                Accessible.name: qsTr("Token novo")
            }
            CopyButton {
                implicitHeight: 38
                what: qsTr("token")
                textToCopy: () => dialog.secret
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 6
            spacing: 10

            Item { Layout.fillWidth: true }
            TButton {
                implicitHeight: 40
                visible: dialog.secret.length === 0
                text: qsTr("Cancelar")
                onClicked: dialog.close()
            }
            TButton {
                implicitHeight: 40
                enabled: dialog.secret.length > 0 || nameField.text.trim().length > 0
                text: dialog.secret.length > 0 ? qsTr("Pronto") : qsTr("Criar token")
                fill: Theme.primary
                stroke: Theme.accent
                ink: Theme.textOnPrimary
                onClicked: dialog.secret.length > 0 ? dialog.close() : dialog.create()
            }
        }
    }
}
