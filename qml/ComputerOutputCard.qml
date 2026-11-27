import QtQuick
import QtQuick.Layouts

// Configurações › Áudio: "Som neste computador" (os mesmos controles do "Aqui" do Master).
SettingsCard {
    title: qsTr("Som neste computador")

    ComputerOutputFields {
        Layout.fillWidth: true
    }
}
