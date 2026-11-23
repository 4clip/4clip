import QtQuick

// Marca de rádio (círculo, ponto quando escolhido) das linhas de escolha única, como a lista de
// fontes NDI do AddNetwork.dc.html. Só desenho: quem escolhe é a linha.
Rectangle {
    id: mark

    property bool checked: false

    implicitWidth: 18
    implicitHeight: 18
    radius: 9
    color: "transparent"
    border.width: 2
    border.color: checked ? Theme.accent : Theme.textTertiary

    Rectangle {
        anchors.centerIn: parent
        width: 8
        height: 8
        radius: 4
        color: Theme.accent
        visible: mark.checked
    }
}
