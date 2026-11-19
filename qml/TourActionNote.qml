import QtQuick
import QtQuick.Layouts

// O que o passo de ação espera do operador (caixa azul do mockup OnboardingTour) e a dica de
// que o tour avança sozinho. `done`: o operador voltou a um passo que já fez.
ColumnLayout {
    id: note

    property string action
    property bool done: false

    spacing: 8

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: actionText.implicitHeight + 20
        radius: Theme.radiusControl
        color: Theme.selected
        border.color: Theme.chipActive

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
            id: actionText
            anchors.left: dot.right
            anchors.leftMargin: 10
            anchors.right: parent.right
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            text: note.action
            color: Theme.accentTextStrong
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
    }

    Text {
        Layout.fillWidth: true
        text: note.done ? qsTr("Você já fez isso. Avance quando quiser.")
                        : qsTr("O tour avança sozinho quando você fizer isso.")
        color: Theme.textTertiary
        font.family: Theme.sans
        font.pixelSize: 11
        wrapMode: Text.WordWrap
    }
}
