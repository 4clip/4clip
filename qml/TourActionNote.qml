import QtQuick
import QtQuick.Layouts

// O que o passo de ação espera do operador (caixa azul do mockup OnboardingTour) e a dica de
// que o tour avança sozinho. `done`: o operador voltou a um passo que já fez. `canDoForMe`: o
// cartão oferece "Fazer por mim".
ColumnLayout {
    id: note

    property string action
    property bool done: false
    property bool canDoForMe: false

    spacing: 8

    TourActionBox {
        Layout.fillWidth: true
        text: note.action
    }

    Text {
        Layout.fillWidth: true
        text: note.done ? qsTr("Você já fez isso. Avance quando quiser.")
                        : note.canDoForMe ? qsTr("O tour avança sozinho quando você fizer isso, ou use “Fazer por mim”.")
                                          : qsTr("O tour avança sozinho quando você fizer isso.")
        color: Theme.textTertiary
        font.family: Theme.sans
        font.pixelSize: 11
        wrapMode: Text.WordWrap
    }
}
