pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import FourclipUi

// Permissões por token (mockup ApiWebsocket): o token principal (pode tudo) e um token por
// aparelho, cada um com as colunas Leitura, Inputs, Transmissão e Áudio. "+ Novo token" cria e
// mostra o token uma vez; o lápis renomeia; o ✕ revoga (quem estava conectado com ele cai).
ApiCard {
    id: card

    required property ApiController api
    readonly property ApiTokenRegistry registry: api.tokens

    readonly property ApiPermissionLabels labels: ApiPermissionLabels {}
    // Rótulos das colunas, na ordem de App.api.tokens.permissionKeys.
    readonly property var columns: labels.columns(registry.permissionKeys)
    readonly property int actionsWidth: 72
    // 96 px como no mockup; menos quando o cartão é estreito, para as colunas caberem.
    readonly property int scopeColumn: Math.max(48, Math.min(96, Math.floor((width - actionsWidth - 220) / 4)))

    title: qsTr("Permissões por token")
    description: qsTr("Dê a cada aparelho só o que ele precisa. Ex.: o Meu Hinário não precisa iniciar a transmissão.")
    contentSpacing: 10

    trailing: TButton {
        implicitHeight: 36
        textSize: 12
        text: qsTr("+ Novo token")
        onClicked: newToken.start()
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: table.implicitHeight + 2
        radius: Theme.radiusControl
        color: "transparent"
        border.color: Theme.cardBorder
        clip: true
        Accessible.role: Accessible.Table
        Accessible.name: qsTr("Permissões")

        ColumnLayout {
            id: table
            x: 1
            y: 1
            width: parent.width - 2
            spacing: 0

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 32
                color: Theme.panel
                radius: Theme.radiusControl

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 8
                    HeaderText { Layout.fillWidth: true; text: qsTr("Token") }
                    Repeater {
                        model: card.columns
                        HeaderText {
                            required property var modelData
                            Layout.preferredWidth: card.scopeColumn
                            horizontalAlignment: Text.AlignHCenter
                            text: modelData.label
                        }
                    }
                    Item { Layout.preferredWidth: card.actionsWidth }
                }
            }

            Divider {}
            ApiTokenRow {
                Layout.fillWidth: true
                Layout.leftMargin: 12
                Layout.rightMargin: 12
                tokenId: ""
                name: ""
                masked: card.api.maskedToken
                permissions: []
                principal: true
                columns: card.columns
                scopeColumn: card.scopeColumn
                actionsWidth: card.actionsWidth
            }

            Repeater {
                model: card.registry.model

                ColumnLayout {
                    id: entry
                    required property string tokenId
                    required property string name
                    required property string masked
                    required property var permissions

                    Layout.fillWidth: true
                    spacing: 0
                    Divider {}
                    ApiTokenRow {
                        Layout.fillWidth: true
                        Layout.leftMargin: 12
                        Layout.rightMargin: 12
                        tokenId: entry.tokenId
                        name: entry.name
                        masked: entry.masked
                        permissions: entry.permissions
                        registry: card.registry
                        columns: card.columns
                        scopeColumn: card.scopeColumn
                        actionsWidth: card.actionsWidth
                        onRevokeRequested: (tokenId, name) => confirmRevoke.ask(tokenId, name)
                    }
                }
            }
        }
    }

    Text {
        Layout.fillWidth: true
        visible: card.registry.model.count === 0
        text: qsTr("Só o token principal por enquanto. Crie um token para cada aparelho e desmarque o que ele não precisa.")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    ApiNewTokenDialog {
        id: newToken
        registry: card.registry
    }

    ConfirmDialog {
        id: confirmRevoke
        property string tokenId
        property string tokenName
        function ask(id, name) {
            tokenId = id
            tokenName = name
            open()
        }
        title: qsTr("Revogar o token %1?").arg(tokenName)
        message: qsTr("Os aparelhos que usam este token são desconectados na hora e não entram mais. Não dá para desfazer.")
        confirmText: qsTr("Revogar")
        onConfirmed: card.registry.revoke(tokenId)
    }

    component Divider: Rectangle {
        Layout.fillWidth: true
        implicitHeight: 1
        color: Theme.panelBorder
    }

    component HeaderText: Text {
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 11
        font.weight: Font.Bold
        font.letterSpacing: 0.8
        font.capitalization: Font.AllUppercase
    }
}
