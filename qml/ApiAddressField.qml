import QtQuick
import QtQuick.Layouts

// "Endereço para conectar" de um servidor WebSocket da API (mockup ApiWebsocket): ws://IP:porta
// em fonte mono, numa caixa com "Copiar".
FormField {
    id: field

    property string address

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
                text: field.address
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
                textToCopy: () => field.address
            }
        }
    }
}
