import QtQuick
import QtQuick.Layouts

// Linha de estado embaixo da lista de aparelhos: "Recebendo som" (verde) quando o escolhido tem
// som, e "Sem som chegando…" depois de alguns segundos de silêncio. No meio, nada.
RowLayout {
    id: status

    property bool receiving: false
    property bool silent: false

    spacing: 6
    opacity: receiving || silent ? 1 : 0

    Rectangle {
        implicitWidth: 7
        implicitHeight: 7
        radius: 3.5
        color: status.receiving ? Theme.success : Theme.neutralDot
    }
    Text {
        Layout.fillWidth: true
        text: status.receiving ? qsTr("Recebendo som") : qsTr("Sem som chegando. Fale no microfone ou confira o cabo.")
        color: status.receiving ? Theme.success : Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 11.5
        wrapMode: Text.WordWrap
    }
}
