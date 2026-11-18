import QtQuick
import QtQuick.Layouts

// Ao lado do formato (mockup SettingsGeneral): impacto no computador e teste de desempenho.
// No mockup (diálogo de 1280 px) os dois ficam numa coluna à direita; aqui vêm embaixo, lado a lado.
RowLayout {
    spacing: 16

    ComputerImpactCard {
        Layout.fillWidth: true
        Layout.preferredWidth: 1
        Layout.alignment: Qt.AlignTop
    }

    PerformanceTestCard {
        Layout.fillWidth: true
        Layout.preferredWidth: 1
        Layout.alignment: Qt.AlignTop
    }
}
