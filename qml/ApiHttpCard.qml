pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import FourclipUi

// API HTTP (mockup ApiWebsocket): liga e desliga; ligada, mostra o endpoint, um exemplo de
// URL e a porta. Usa o mesmo token do WebSocket.
ApiCard {
    id: card

    required property ApiController api

    title: qsTr("API HTTP")
    description: qsTr("Comandos simples por URL, no estilo da API do vMix. Útil para Companion, planilhas e automações.")
    status: api.httpStatus
    running: api.httpRunning
    switchable: true
    checked: api.httpEnabled
    expanded: api.httpEnabled
    contentSpacing: 12
    onToggled: on => card.api.httpEnabled = on

    InfoLine {
        label: qsTr("Endpoint")
        value: card.api.httpAddress
        copyable: true
    }
    InfoLine {
        label: qsTr("Exemplo")
        value: "GET /api/v1/function?name=Cut&input=2"
        boxed: true
    }
    ApiPortField {
        Layout.fillWidth: false
        Layout.preferredWidth: 120
        port: card.api.httpPort
        defaultPort: card.api.defaultHttpPort
        otherPorts: [card.api.webSocketPort, card.api.obsWebSocket.port]
        minPort: card.api.minPort
        maxPort: card.api.maxPort
        accessibleName: qsTr("Porta da API HTTP")
        onPortEdited: value => card.api.httpPort = value
    }

    // Rótulo à esquerda e valor em fonte mono (em caixa, para exemplos de código).
    component InfoLine: RowLayout {
        id: line

        property string label
        property string value
        property bool boxed: false
        property bool copyable: false

        Layout.fillWidth: true
        spacing: 10

        Text {
            Layout.preferredWidth: 70
            text: line.label
            color: Theme.textButton
            font.family: Theme.sans
            font.pixelSize: 12
            font.weight: Font.DemiBold
        }
        Rectangle {
            // Cresce até o tamanho do texto; o espaço que sobra fica para o Item no fim. O ceil e
            // o 1 px de folga evitam que o arredondamento do layout corte o fim ("…/api/…").
            readonly property real fullWidth: Math.ceil(valueText.implicitWidth) + 1 + (line.boxed ? 16 : 0)

            Layout.fillWidth: true
            Layout.maximumWidth: fullWidth
            implicitWidth: fullWidth
            implicitHeight: valueText.implicitHeight + (line.boxed ? 12 : 0)
            radius: 6
            color: line.boxed ? Theme.field : "transparent"
            border.color: line.boxed ? Theme.fieldBorder : "transparent"

            Text {
                id: valueText
                anchors.fill: parent
                anchors.margins: line.boxed ? 6 : 0
                anchors.leftMargin: line.boxed ? 8 : 0
                text: line.value
                color: line.boxed ? Theme.textSecondary : Theme.text
                font.family: Theme.mono
                font.pixelSize: 12
                elide: Text.ElideRight
                verticalAlignment: Text.AlignVCenter
                Accessible.role: Accessible.StaticText
                Accessible.name: qsTr("%1: %2").arg(line.label).arg(line.value)
            }
        }
        CopyButton {
            visible: line.copyable
            implicitHeight: 28
            leftPadding: 10
            rightPadding: 10
            textSize: 12
            what: line.label
            textToCopy: () => line.value
        }
        Item { Layout.fillWidth: true }
    }
}
