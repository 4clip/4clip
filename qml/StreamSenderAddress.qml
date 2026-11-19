pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Modo listener: o endereço que quem envia (OBS, Larix no celular, outra igreja) precisa digitar,
// com este computador na rede local. Um por rede ligada (Ethernet, Wi-Fi), a rede local primeiro;
// a lista é lida de novo de tempos em tempos (o Wi-Fi pode trocar com o diálogo aberto).
Rectangle {
    id: box

    property string url
    property int latency: StreamUrls.defaultLatencyMs
    property var addresses: StreamUrls.localAddresses()

    implicitHeight: content.implicitHeight + 24
    radius: Theme.radiusControl
    color: Theme.card
    border.color: Theme.cardBorder

    Timer {
        interval: 5000
        repeat: true
        running: box.visible
        onTriggered: box.addresses = StreamUrls.localAddresses()
    }

    ColumnLayout {
        id: content
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            Text {
                text: qsTr("Envie este endereço para quem vai transmitir")
                color: Theme.textButton
                font.family: Theme.sans
                font.pixelSize: 12
                font.weight: Font.DemiBold
            }
            InfoTip {
                text: qsTr("No celular (Larix Broadcaster): Conexões › nova conexão SRT, cole o endereço e use a mesma senha. No OBS: Configurações › Transmissão › Personalizado, cole o endereço em Servidor. Pela internet, quem envia precisa do IP público e da porta liberada no roteador.")
            }
        }

        Text {
            visible: box.addresses.length === 0
            Layout.fillWidth: true
            text: qsTr("Este computador não está em nenhuma rede agora. Ligue o cabo ou o Wi-Fi.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }

        Repeater {
            model: box.addresses

            delegate: RowLayout {
                id: row

                required property var modelData
                readonly property string address: StreamUrls.senderUrl(modelData.address, box.url, box.latency)

                Layout.fillWidth: true
                spacing: 8
                Text {
                    text: row.modelData.name
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 11
                }
                Text {
                    Layout.fillWidth: true
                    text: row.address
                    color: Theme.text
                    font.family: Theme.mono
                    font.pixelSize: 12
                    elide: Text.ElideMiddle
                }
                CopyButton {
                    implicitHeight: 32
                    what: qsTr("endereço SRT")
                    textToCopy: () => row.address
                }
            }
        }
    }
}
