import QtQuick

// Caixa azul do tour (mockup OnboardingTour): ponto de acento e o texto do que fazer. Usada no
// cartão do passo (TourActionNote) e na faixa do diálogo "Adicionar input" (TourDialogHint).
Rectangle {
    id: box

    property string text

    implicitHeight: boxText.implicitHeight + 20
    radius: Theme.radiusControl
    color: Theme.selected
    border.color: Theme.chipActive
    Accessible.role: Accessible.StaticText
    Accessible.name: box.text

    Rectangle {
        id: dot
        x: 12
        anchors.verticalCenter: parent.verticalCenter
        width: 8
        height: 8
        radius: 4
        color: Theme.accent
    }
    Text {
        id: boxText
        anchors.left: dot.right
        anchors.leftMargin: 10
        anchors.right: parent.right
        anchors.rightMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        text: box.text
        color: Theme.accentTextStrong
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }
}
