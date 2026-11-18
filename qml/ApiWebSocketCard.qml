import QtQuick
import QtQuick.Layouts

import TakeUi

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

        FormField {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop
            label: qsTr("Endereço para conectar")
            info: qsTr("IP deste computador na rede local. Celulares e outros aparelhos precisam estar na mesma rede.")

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 38
                radius: 7
                color: Theme.field
                border.color: Theme.fieldBorder

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 5
                    spacing: 8

                    Text {
                        Layout.fillWidth: true
                        text: card.api.webSocketAddress
                        color: Theme.text
                        font.family: Theme.mono
                        font.pixelSize: 12
                        elide: Text.ElideRight
                        Accessible.role: Accessible.StaticText
                        Accessible.name: qsTr("Endereço: %1").arg(text)
                    }
                    CopyButton {
                        implicitHeight: 28
                        leftPadding: 10
                        rightPadding: 10
                        textSize: 12
                        what: qsTr("endereço")
                        textToCopy: () => card.api.webSocketAddress
                    }
                }
            }
        }

        ApiPortField {
            // O campo de dentro preenche a largura; sem limite, a porta disputaria o espaço.
            Layout.fillWidth: false
            Layout.preferredWidth: 120
            Layout.alignment: Qt.AlignTop
            port: card.api.webSocketPort
            defaultPort: card.api.defaultWebSocketPort
            otherPort: card.api.httpPort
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
