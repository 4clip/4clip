import QtQuick
import QtQuick.Layouts

// Cartão "Internet (upload)": quanto os destinos ligados vão usar. O teste de velocidade
// fica para uma etapa futura; por ora mostra a soma e a recomendação.
Rectangle {
    id: card

    readonly property real total: App.streaming.totalMegabits
    readonly property int active: App.streaming.enabledCount

    implicitHeight: content.implicitHeight + 28
    radius: Theme.radiusCard
    color: Theme.card
    border.color: Theme.cardBorder

    function mbps(value) {
        return Number(value).toLocaleString(Qt.locale(), "f", 1)
    }

    ColumnLayout {
        id: content
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        anchors.margins: 14
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            Text {
                text: qsTr("Internet (upload)").toUpperCase()
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 11
                font.weight: Font.Bold
                font.letterSpacing: 1.2
            }
            InfoTip {
                text: qsTr("Recomendado: usar no máximo 70% do upload da internet. A soma inclui vídeo e áudio de todos os destinos ativos.")
            }
            Item { Layout.fillWidth: true }
            // Desligado de propósito: medir o upload de verdade exige mandar vídeo a um servidor
            // que aceite e conte os bytes. O RTMP do YouTube e do Facebook só aceita isso
            // publicando com a chave (o evento vai ao ar), e o aperto de mão do "Testar conexão"
            // tem poucos bytes para medir banda. Um número inventado seria pior que nenhum; a
            // taxa real aparece na saúde da transmissão (OutputHealth) assim que ela começa.
            TButton {
                implicitHeight: 36
                textSize: 12
                text: qsTr("Testar velocidade")
                enabled: false
                Accessible.description: qsTr("Indisponível: medir o upload exige transmitir de verdade. Use Testar conexão em cada destino; a taxa real aparece na barra do rodapé ao transmitir.")
            }
        }

        Text {
            Layout.fillWidth: true
            text: card.active === 0 ? qsTr("Nenhum destino ativo.")
                : card.active === 1 ? qsTr("1 destino ativo · %1 Mbps de upload").arg(card.mbps(card.total))
                                    : qsTr("%1 destinos ativos · %2 Mbps de upload").arg(card.active).arg(card.mbps(card.total))
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 14
            font.weight: Font.DemiBold
        }
        Text {
            Layout.fillWidth: true
            visible: card.active > 0
            text: qsTr("A internet da igreja precisa de pelo menos %1 Mbps de upload livres para isso.")
                  .arg(card.mbps(card.total / 0.7))
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
    }
}
