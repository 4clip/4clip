import QtQuick
import QtQuick.Layouts

import FourclipUi

// Servidor WebSocket (mockup ApiWebsocket): liga e desliga, endereço para conectar com
// "Copiar", porta e o token de acesso principal.
ApiCard {
    id: card

    required property ApiController api

    title: qsTr("Servidor WebSocket")
    description: qsTr("Controle em tempo real: trocar inputs, ligar overlays, avançar slides, ler o tally.")
    status: api.webSocketStatus
    running: api.webSocketRunning
    switchable: true
    checked: api.webSocketEnabled
    onToggled: on => card.api.webSocketEnabled = on

    RowLayout {
        Layout.fillWidth: true
        spacing: 12

        ApiAddressField {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop
            address: card.api.webSocketAddress
        }

        ApiPortField {
            // O campo de dentro preenche a largura; sem limite, a porta disputaria o espaço.
            Layout.fillWidth: false
            Layout.preferredWidth: 120
            Layout.alignment: Qt.AlignTop
            port: card.api.webSocketPort
            defaultPort: card.api.defaultWebSocketPort
            otherPorts: [card.api.httpPort, card.api.obsWebSocket.port]
            minPort: card.api.minPort
            maxPort: card.api.maxPort
            accessibleName: qsTr("Porta do servidor WebSocket")
            onPortEdited: value => card.api.webSocketPort = value
        }
    }

    ApiTokenField {
        Layout.fillWidth: true
        api: card.api
    }
}
