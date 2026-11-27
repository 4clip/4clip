import QtQuick

// Lápis pequeno que abre a janela de edição (cartão e cabeçalho de bloco da Programação).
Item {
    id: button

    property color color: Theme.textSecondary
    signal clicked

    implicitWidth: 18
    implicitHeight: 18
    Accessible.role: Accessible.Button
    Accessible.onPressAction: button.clicked()

    Rectangle {
        anchors.fill: parent
        radius: 4
        color: Theme.button
        border.color: hover.hovered ? Theme.accentText : Theme.fieldBorder
    }
    LineIcon {
        anchors.centerIn: parent
        size: 12
        strokeWidth: 2
        color: hover.hovered ? Theme.accentText : button.color
        path: "M4 20h4L18.5 9.5a2.1 2.1 0 0 0-3-3L5 17v3z M13.5 6.5l3 3"
    }
    HoverHandler {
        id: hover
        cursorShape: Qt.PointingHandCursor
    }
    TapHandler {
        onTapped: button.clicked()
    }
}
