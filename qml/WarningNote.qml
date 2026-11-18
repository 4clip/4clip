import QtQuick

// Aviso em faixa amarela dentro de um cartão (ex.: o 4K nas Configurações › Vídeo): um texto curto
// que o operador precisa ler antes de seguir.
Rectangle {
    id: note

    property string text

    implicitHeight: label.implicitHeight + 20
    radius: Theme.radiusControl
    color: Qt.alpha(Theme.warning, 0.1)
    border.color: Qt.alpha(Theme.warning, 0.35)
    Accessible.role: Accessible.StaticText
    Accessible.name: note.text

    Text {
        id: label
        anchors.fill: parent
        anchors.margins: 10
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        text: note.text
        color: Theme.warning
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
        verticalAlignment: Text.AlignVCenter
    }
}
