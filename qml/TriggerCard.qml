pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Um gatilho da lista, como no mockup: quando, tipo, ação e a função equivalente.
Rectangle {
    id: card

    property string when
    property string action
    property string detail
    // O alvo do gatilho não existe aqui (ex.: webhook apagado): a ação aparece como aviso.
    property bool warning: false
    signal removeRequested

    implicitHeight: cardBody.implicitHeight + 24
    radius: Theme.radiusCard
    color: Theme.card
    border.color: Theme.cardBorder

    ColumnLayout {
        id: cardBody
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Rectangle {
                implicitWidth: whenText.implicitWidth + 16
                implicitHeight: 22
                radius: 5
                color: Theme.panelBorder

                Text {
                    id: whenText
                    anchors.centerIn: parent
                    text: card.when
                    color: Theme.text
                    font.family: Theme.sans
                    font.pixelSize: 11
                    font.weight: Font.Bold
                }
            }

            Item { Layout.fillWidth: true }

            Text {
                text: qsTr("AÇÃO")
                color: Theme.textButton
                font.family: Theme.sans
                font.pixelSize: 11
                font.weight: Font.Bold
                font.letterSpacing: 0.6
            }

            TButton {
                implicitWidth: 30
                implicitHeight: 30
                leftPadding: 0
                rightPadding: 0
                text: "✕"
                ink: Theme.textSecondary
                Accessible.name: qsTr("Remover gatilho")
                onClicked: card.removeRequested()
            }
        }

        Text {
            Layout.fillWidth: true
            text: card.action
            color: card.warning ? Theme.warningText : Theme.text
            font.family: Theme.sans
            font.pixelSize: 13
            font.weight: Font.DemiBold
            wrapMode: Text.WordWrap
        }

        Text {
            Layout.fillWidth: true
            text: card.detail
            color: Theme.textSecondary
            font.family: Theme.mono
            font.pixelSize: 11
            wrapMode: Text.WrapAnywhere
        }
    }
}
