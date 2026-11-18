import QtQuick
import QtQuick.Controls.Basic

// Divisão arrastável entre áreas da janela principal: um traço discreto que acende ao passar o
// mouse. O SplitView fica com os cliques; quem trata arraste e duplo clique é o Main.qml
// (App.workspace.topReleased/mixerReleased).
Rectangle {
    id: handle

    property bool vertical: false // true: divisão em pé (entre colunas)

    implicitWidth: vertical ? 8 : 0
    implicitHeight: vertical ? 0 : 8
    color: "transparent"

    Rectangle {
        anchors.centerIn: parent
        width: handle.vertical ? 3 : 48
        height: handle.vertical ? 48 : 3
        radius: 1.5
        color: handle.SplitHandle.pressed ? Theme.accent : Theme.panelBorder
        visible: handle.SplitHandle.hovered || handle.SplitHandle.pressed
    }
}
