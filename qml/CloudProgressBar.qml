import QtQuick

// Barra fina de progresso de um envio (0 a 1). Pausado fica em cinza.
Rectangle {
    id: bar

    property real value: 0
    property bool paused: false

    implicitHeight: 4
    radius: 2
    color: Theme.field
    Accessible.role: Accessible.ProgressBar
    Accessible.name: qsTr("Progresso do envio: %1%").arg(Math.floor(bar.value * 100))

    Rectangle {
        width: parent.width * Math.max(0, Math.min(1, bar.value))
        height: parent.height
        radius: parent.radius
        color: bar.paused ? Theme.neutralDot : Theme.accent
    }
}
