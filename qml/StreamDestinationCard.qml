pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Um destino de transmissão (Configurações › Transmissão). Cada mudança vai direto para
// App.streaming; a chave vai para o Keychain e nunca volta para a tela.
Rectangle {
    id: card

    required property var destination
    property int number: 1
    readonly property string destinationId: destination.id
    readonly property bool custom: destination.service === "custom"
    // {state: "testing" | "ok" | "failed", message} do último "Testar conexão"; undefined sem teste.
    readonly property var test: App.streamTest.results[destinationId]

    implicitHeight: content.implicitHeight + 28
    radius: Theme.radiusCard
    color: Theme.card
    border.color: Theme.cardBorder

    function update(field, value) {
        const fields = {}
        fields[field] = value
        App.streaming.updateDestination(destinationId, fields)
    }

    ColumnLayout {
        id: content
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        anchors.margins: 14
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Column {
                Layout.fillWidth: true
                Text {
                    text: qsTr("Destino %1").arg(card.number).toUpperCase()
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 11
                    font.weight: Font.Bold
                    font.letterSpacing: 1.2
                }
                Text {
                    text: card.destination.name
                    color: Theme.text
                    font.family: Theme.sans
                    font.pixelSize: 15
                    font.weight: Font.DemiBold
                }
            }
            TSwitchRow {
                Layout.preferredWidth: 150
                color: "transparent"
                border.width: 0
                title: card.destination.enabled ? qsTr("Ligado") : qsTr("Desligado")
                checked: card.destination.enabled
                onToggled: on => card.update("enabled", on)
            }
            TButton {
                implicitWidth: 36
                implicitHeight: 36
                leftPadding: 0
                rightPadding: 0
                text: "×"
                textSize: 16
                fill: Theme.dangerBg
                stroke: Theme.dangerBorder
                ink: Theme.dangerText
                Accessible.name: qsTr("Remover destino %1").arg(card.number)
                onClicked: App.streaming.removeDestination(card.destinationId)
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 14
            opacity: card.destination.enabled ? 1 : 0.5

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 12
                rowSpacing: 14

                FormField {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    label: qsTr("Serviço")
                    TComboBox {
                        Layout.fillWidth: true
                        model: [{ id: "youtube", name: qsTr("YouTube") },
                                { id: "facebook", name: qsTr("Facebook Live (RTMPS)") },
                                { id: "custom", name: qsTr("RTMP personalizado") }]
                        currentIndex: count > 0 ? indexOfValue(card.destination.service) : -1
                        Accessible.name: qsTr("Serviço do destino %1").arg(card.number)
                        onActivated: card.update("service", currentValue)
                    }
                }
                FormField {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    label: qsTr("URL do servidor")
                    info: card.custom ? qsTr("Começa com rtmp:// ou rtmps://. O site da sua plataforma informa.")
                                      : qsTr("Fixa para este serviço.")
                    TTextField {
                        Layout.fillWidth: true
                        mono: true
                        readOnly: !card.custom
                        text: card.custom ? card.destination.server : card.destination.effectiveServer
                        placeholderText: "rtmp://"
                        onEditingFinished: if (card.custom) card.update("server", text)
                    }
                }
            }

            StreamKeyField {
                Layout.fillWidth: true
                destinationId: card.destinationId
                hasKey: card.destination.hasKey
                service: card.destination.service
            }

            StreamWatchUrlField {
                Layout.fillWidth: true
                destinationId: card.destinationId
                watchUrl: card.destination.watchUrl
                number: card.number
            }

            StreamQualityChoice {
                Layout.fillWidth: true
                quality: card.destination.quality
                onChosen: quality => card.update("quality", quality)
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 12

                FormField {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    label: qsTr("Encoder de vídeo")
                    TComboBox {
                        Layout.fillWidth: true
                        model: [{ id: "hardware", name: qsTr("Hardware · Apple VideoToolbox (recomendado)") },
                                { id: "software", name: qsTr("Software · x264 (usa mais CPU)") }]
                        currentIndex: count > 0 ? indexOfValue(card.destination.encoder) : -1
                        Accessible.name: qsTr("Encoder do destino %1").arg(card.number)
                        onActivated: card.update("encoder", currentValue)
                    }
                }
                FormField {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    label: qsTr("Áudio")
                    TComboBox {
                        Layout.fillWidth: true
                        model: [{ id: 128, name: qsTr("AAC · 128 kbps") },
                                { id: 160, name: qsTr("AAC · 160 kbps (padrão)") },
                                { id: 256, name: qsTr("AAC · 256 kbps (louvor com banda)") }]
                        currentIndex: count > 0 ? indexOfValue(card.destination.audioKbps) : -1
                        Accessible.name: qsTr("Áudio do destino %1").arg(card.number)
                        onActivated: card.update("audioKbps", currentValue)
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                // O problema do destino (ex.: falta a chave) fica sempre à vista; o resultado do
                // teste vem embaixo dele, sem escondê-lo.
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4

                    Text {
                        Layout.fillWidth: true
                        visible: card.destination.problem.length > 0 || card.test === undefined
                        text: card.destination.problem.length > 0 ? card.destination.problem
                                                                  : qsTr("Pronto para transmitir.")
                        color: card.destination.problem.length > 0 ? Theme.warning : Theme.success
                        font.family: Theme.sans
                        font.pixelSize: 12
                        wrapMode: Text.WordWrap
                    }
                    // Resultado do "Testar conexão" (App.streamTest), como o selo do mockup Streaming.
                    Text {
                        Layout.fillWidth: true
                        visible: card.test !== undefined
                        text: card.test !== undefined ? card.test.message : ""
                        color: card.test === undefined ? Theme.textSecondary
                             : card.test.state === "ok" ? Theme.success
                             : card.test.state === "failed" ? Theme.warning : Theme.accentText
                        font.family: Theme.sans
                        font.pixelSize: 12
                        wrapMode: Text.WordWrap
                    }
                }
                // Conecta ao servidor sem ir ao ar (aperto de mão do RTMP, sem a chave).
                TButton {
                    implicitHeight: 36
                    textSize: 12
                    text: qsTr("Testar conexão")
                    enabled: card.test === undefined || card.test.state !== "testing"
                    Accessible.name: qsTr("Testar a conexão do destino %1").arg(card.number)
                    onClicked: App.streamTest.test(card.destinationId)
                }
            }
        }
    }
}
