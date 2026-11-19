import QtQuick
import QtQuick.Layouts

// Faixa âmbar do modo treino (mockup OnboardingTour): aparece enquanto App.training está ligado.
Rectangle {
    implicitWidth: row.implicitWidth + 28
    implicitHeight: 32
    radius: 16
    color: Theme.warningBg
    border.color: Theme.warningBorder
    Accessible.role: Accessible.StaticText
    Accessible.name: label.text

    RowLayout {
        id: row
        anchors.centerIn: parent
        spacing: 8

        // Ícone de aviso: círculo com o "!" desenhado.
        Rectangle {
            implicitWidth: 14
            implicitHeight: 14
            radius: 7
            color: "transparent"
            border.color: Theme.warningText
            border.width: 2
            Rectangle { x: 6; y: 3; width: 2; height: 5; radius: 1; color: Theme.warningText }
            Rectangle { x: 6; y: 9; width: 2; height: 2; radius: 1; color: Theme.warningText }
        }
        Text {
            id: label
            text: qsTr("Modo treino: nada vai ao ar e nenhum preset seu é alterado")
            color: Theme.warningText
            font.family: Theme.sans
            font.pixelSize: 12
        }
    }
}
