import QtQuick
import QtQuick.Layouts

import TakeUi

// Configurações › API e WebSocket (design/mockup/ApiWebsocket): servidores WebSocket e HTTP,
// token principal, permissões por token, pareamento do app mobile e clientes conectados. Vale
// para este computador (QSettings), não para o preset. obs-websocket fica desligado (etapa 5b).
ColumnLayout {
    id: page

    readonly property ApiController api: App.api
    // Coluna da direita (pareamento e clientes): 340 px como no mockup; só encolhe (até 300) em
    // janelas estreitas, senão a linha do cliente não cabe o IP e o tempo.
    readonly property int sideWidth: Math.min(340, Math.max(300, Math.round(width * 0.4)))

    spacing: 16

    // A rede pode ter mudado com o app aberto.
    Component.onCompleted: api.refreshAddress()

    RowLayout {
        Layout.fillWidth: true
        spacing: 16

        SettingsPageHeader {
            Layout.fillWidth: true
            title: qsTr("API e WebSocket")
            description: qsTr("Permite que o app de celular, o Stream Deck e outros programas da igreja controlem o Take pela rede local.")
        }
        // Etapa 5 (site de documentação): o app instalado não tem como abrir docs/API.md do
        // repositório; o link liga quando a documentação estiver publicada.
        TButton {
            Layout.alignment: Qt.AlignTop
            implicitHeight: 36
            enabled: false
            opacity: 0.45 // desligado precisa parecer desligado: o TButton com ink próprio não apaga sozinho
            text: qsTr("Documentação da API ↗")
            fill: "transparent"
            stroke: "transparent"
            ink: Theme.accentText
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 16

        ColumnLayout {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop
            spacing: 16

            ApiWebSocketCard { Layout.fillWidth: true; api: page.api }
            ApiHttpCard { Layout.fillWidth: true; api: page.api }

            // Etapa 5 (próxima rodada): protocolo obs-websocket v5 na porta 4455.
            ApiCard {
                Layout.fillWidth: true
                title: qsTr("Aceitar clientes do protocolo obs-websocket v5")
                description: qsTr("Apps feitos para o OBS (Touch Portal, plugins de Stream Deck, bots) passam a funcionar com o Take sem mudar nada. Usa a porta 4455 e o mesmo token. Cenas do OBS viram inputs.")
                switchable: true
                expanded: false
                enabled: false
                opacity: 0.45
            }
        }

        ColumnLayout {
            Layout.preferredWidth: page.sideWidth
            Layout.maximumWidth: page.sideWidth
            Layout.alignment: Qt.AlignTop
            spacing: 16

            ApiPairingCard { Layout.fillWidth: true; api: page.api }
            ApiClientsCard { Layout.fillWidth: true; api: page.api }
        }
    }

    // Na largura toda: na coluna da esquerda as quatro colunas de permissão (96 px no mockup),
    // o nome e as ações não cabem com a janela de Configurações no tamanho comum.
    ApiPermissionsCard { Layout.fillWidth: true; api: page.api }

    RowLayout {
        Layout.fillWidth: true
        spacing: 12

        TButton {
            text: qsTr("Restaurar padrões")
            onClicked: page.api.restoreDefaults()
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("Desliga os servidores e volta às portas %1 e %2. Vale para este computador, não para o preset.")
                  .arg(page.api.defaultWebSocketPort).arg(page.api.defaultHttpPort)
            color: Theme.textTertiary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
    }
}
