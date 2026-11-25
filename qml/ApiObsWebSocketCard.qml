import QtQuick
import QtQuick.Layouts

import FourclipUi

// Compatibilidade obs-websocket v5 (mockup ApiWebsocket): liga e desliga o servidor que fala o
// protocolo do OBS; ligado, mostra o endereço com "Copiar", a porta (4455, a que os apps do OBS
// já trazem) e qual senha usar no app.
ApiCard {
    id: card

    required property ApiController api
    readonly property ApiChannel channel: api.obsWebSocket

    title: qsTr("Aceitar clientes do protocolo obs-websocket v5")
    description: qsTr("Apps feitos para o OBS (Touch Portal, plugins de Stream Deck, bots) passam a funcionar com o 4clip sem mudar nada. Usa a porta %1 e o mesmo token. Cenas do OBS viram inputs.")
                 .arg(channel.port)
    status: channel.status
    running: channel.running
    switchable: true
    checked: channel.enabled
    expanded: channel.enabled
    contentSpacing: 12
    onToggled: on => card.channel.enabled = on

    RowLayout {
        Layout.fillWidth: true
        spacing: 12

        ApiAddressField {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop
            address: card.channel.address
        }

        ApiPortField {
            Layout.fillWidth: false
            Layout.preferredWidth: 120
            Layout.alignment: Qt.AlignTop
            port: card.channel.port
            defaultPort: card.channel.defaultPort
            otherPorts: [card.api.webSocketPort, card.api.httpPort]
            minPort: card.api.minPort
            maxPort: card.api.maxPort
            accessibleName: qsTr("Porta do obs-websocket")
            onPortEdited: value => card.channel.port = value
        }
    }

    Text {
        Layout.fillWidth: true
        text: qsTr("No app, use como senha o token principal ou um token de aparelho.")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }
}
