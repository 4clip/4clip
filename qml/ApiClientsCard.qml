pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import FourclipUi

// "Conectados agora" (mockup ApiWebsocket): aparelhos e programas ligados ao WebSocket do 4clip
// ou ao obs-websocket, com o protocolo, IP, o token usado, há quanto tempo e "Desconectar".
ApiCard {
    id: card

    required property ApiController api
    // Relógio da tela para o "há X min" andar sozinho.
    property double now: Date.now()

    readonly property int minuteMs: 60000

    title: qsTr("Conectados agora")
    contentSpacing: 10

    // Duração desde a entrada, no formato do mockup ("há 34 min", "há 1 h 02 min").
    function since(connectedAt) {
        const minutes = Math.max(0, Math.floor((now - connectedAt.getTime()) / minuteMs))
        if (minutes < 1)
            return qsTr("agora")
        if (minutes < 60)
            return qsTr("há %n min", "", minutes)
        return qsTr("há %1 h %2 min").arg(Math.floor(minutes / 60)).arg(String(minutes % 60).padStart(2, "0"))
    }

    // %1 e %2 numa passada só: o nome do token vem do operador ou da rede e pode ter um "%1",
    // que um .arg encadeado trocaria de novo.
    function fill(template, first, second) {
        return template.replace(/%([12])/g, (match, n) => n === "1" ? first : second)
    }

    function isLocal(address) {
        return address === "127.0.0.1" || address === "::1"
    }

    // Nome do protocolo (marca, sem tradução): "obs-websocket" ou a API do próprio 4clip.
    function protocolLabel(protocol) {
        return protocol === "obs-websocket" ? "obs-websocket" : "4clip"
    }

    Timer {
        interval: card.minuteMs / 2
        repeat: true
        running: card.visible && card.api.clients.count > 0
        onTriggered: card.now = Date.now()
    }

    // Selo com a contagem, à direita do título.
    trailing: Rectangle {
        implicitWidth: Math.max(22, countText.implicitWidth + 16)
        implicitHeight: 22
        radius: 11
        color: card.api.clients.count > 0 ? Theme.successBg : Theme.button
        Accessible.role: Accessible.StaticText
        Accessible.name: card.api.clients.count === 1 ? qsTr("1 conectado") : qsTr("%1 conectados").arg(card.api.clients.count)

        Text {
            id: countText
            anchors.centerIn: parent
            text: card.api.clients.count
            color: card.api.clients.count > 0 ? Theme.success : Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            font.weight: Font.Bold
        }
    }

    Text {
        Layout.fillWidth: true
        visible: card.api.clients.count === 0
        text: card.api.webSocketRunning || card.api.obsWebSocket.running
              ? qsTr("Nenhum aparelho conectado.")
              : qsTr("Ligue o servidor WebSocket ou o obs-websocket para os aparelhos conectarem.")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    Repeater {
        model: card.api.clients

        ClientRow {}
    }

    component ClientRow: Rectangle {
        id: row

        required property int clientId
        required property string name
        required property string address
        required property var connectedAt
        required property string tokenName
        required property string protocol

        readonly property bool isObs: protocol === "obs-websocket"
        // O obs-websocket não manda o nome do cliente.
        readonly property string displayName: name.length > 0 ? name : isObs ? qsTr("App para OBS") : qsTr("Sem nome")
        readonly property string tokenLabel: tokenName.length > 0 ? tokenName : qsTr("Principal")

        Layout.fillWidth: true
        implicitHeight: Math.max(54, rowContent.implicitHeight + 20)
        radius: Theme.radiusControl
        color: Theme.panel
        border.color: Theme.cardBorder

        RowLayout {
            id: rowContent
            anchors.fill: parent
            anchors.margins: 10
            spacing: 10

            // Inicial do nome: o hello não diz que tipo de aparelho é.
            Rectangle {
                implicitWidth: 32
                implicitHeight: 32
                radius: 7
                color: Theme.button
                Text {
                    anchors.centerIn: parent
                    text: row.displayName.charAt(0).toUpperCase()
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    Layout.fillWidth: true
                    text: row.displayName
                    color: Theme.text
                    font.family: Theme.sans
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }
                // IP em mono, como no mockup; quebra a linha em vez de cortar o IP ou o tempo.
                Flow {
                    Layout.fillWidth: true
                    spacing: 4

                    ProtocolBadge { label: card.protocolLabel(row.protocol) }
                    Text {
                        visible: !card.isLocal(row.address)
                        text: row.address
                        color: Theme.textSecondary
                        font.family: Theme.mono
                        font.pixelSize: 12
                    }
                    Text {
                        width: Math.min(implicitWidth, parent.width)
                        text: card.isLocal(row.address)
                              ? card.fill(qsTr("Neste computador · %1 · %2"), row.tokenLabel, card.since(row.connectedAt))
                              : card.fill(qsTr("· %1 · %2"), row.tokenLabel, card.since(row.connectedAt))
                        color: Theme.textSecondary
                        font.family: Theme.sans
                        font.pixelSize: 12
                        wrapMode: Text.WordWrap
                    }
                }
            }
            TButton {
                implicitHeight: 30
                leftPadding: 10
                rightPadding: 10
                textSize: 12
                text: qsTr("Desconectar")
                fill: Theme.dangerBg
                stroke: Theme.dangerBorder
                ink: Theme.dangerText
                Accessible.name: qsTr("Desconectar %1").arg(row.displayName)
                onClicked: card.api.disconnectClient(row.clientId)
            }
        }
    }

    // Selo pequeno com o protocolo por onde o cliente entrou.
    component ProtocolBadge: Rectangle {
        id: badge

        property string label

        implicitWidth: badgeText.implicitWidth + 12
        implicitHeight: 18
        radius: 9
        color: Theme.button
        Accessible.role: Accessible.StaticText
        Accessible.name: qsTr("Protocolo: %1").arg(label)

        Text {
            id: badgeText
            anchors.centerIn: parent
            text: badge.label
            color: Theme.textSecondary
            font.family: Theme.mono
            font.pixelSize: 11
        }
    }
}
