import QtQuick

// Barra fina de progresso sem porcentagem: um trecho que corre de um lado ao outro enquanto
// `running`. Para trabalho que não diz quanto falta (conversão de apresentação).
Rectangle {
    id: bar

    property bool running: true
    property string label: ""

    implicitHeight: 6
    radius: 3
    color: Theme.field
    clip: true
    Accessible.role: Accessible.ProgressBar
    Accessible.name: bar.label

    Rectangle {
        id: runner
        width: bar.width * 0.3
        height: parent.height
        radius: parent.radius
        color: Theme.accent

        NumberAnimation on x {
            running: bar.running && bar.visible
            loops: Animation.Infinite
            from: -runner.width
            to: bar.width
            duration: 1200
            easing.type: Easing.InOutQuad
        }
    }
}
