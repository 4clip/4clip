pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import TakeUi

// Permissões por token (mockup ApiWebsocket). Etapa 5 (próxima rodada): tokens por aparelho
// com escopos. Hoje só existe o token principal, que pode tudo; a tabela mostra isso, desligada.
ApiCard {
    id: card

    required property ApiController api

    readonly property var scopes: [qsTr("Leitura"), qsTr("Inputs"), qsTr("Transmissão"), qsTr("Áudio")]
    // 96 px como no mockup; menos quando o cartão é estreito, para as quatro colunas caberem.
    readonly property int scopeColumn: Math.min(96, Math.floor(width * 0.17))

    title: qsTr("Permissões por token")
    description: qsTr("Dê a cada aparelho só o que ele precisa. Ex.: o Meu Hinário não precisa iniciar a transmissão.")
    contentSpacing: 10
    enabled: false
    opacity: 0.45

    trailing: TButton {
        implicitHeight: 36
        textSize: 12
        text: qsTr("+ Novo token")
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: table.implicitHeight + 2
        radius: Theme.radiusControl
        color: "transparent"
        border.color: Theme.cardBorder
        clip: true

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
                        model: card.scopes
                        HeaderText {
                            required property string modelData
                            Layout.preferredWidth: card.scopeColumn
                            horizontalAlignment: Text.AlignHCenter
                            text: modelData
                        }
                    }
                }
            }

            Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.panelBorder }

            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 12
                Layout.rightMargin: 12
                Layout.minimumHeight: 48
                spacing: 8

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 1
                    Text {
                        text: qsTr("Principal")
                        color: Theme.text
                        font.family: Theme.sans
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                    }
                    Text {
                        text: card.api.maskedToken
                        color: Theme.textSecondary
                        font.family: Theme.mono
                        font.pixelSize: 11
                    }
                }
                Repeater {
                    model: card.scopes
                    Item {
                        Layout.preferredWidth: card.scopeColumn
                        implicitHeight: 22
                        Rectangle {
                            anchors.centerIn: parent
                            width: 22
                            height: 22
                            radius: 5
                            color: Theme.primary
                            border.color: Theme.accent
                            border.width: 1.5
                            Text {
                                anchors.centerIn: parent
                                text: "✓"
                                color: "#FFFFFF"
                                font.pixelSize: 13
                                font.weight: Font.Bold
                            }
                        }
                    }
                }
            }
        }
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
