import QtQuick
import QtQuick.Layouts

// Configurações › Geral. Hoje: idioma da interface.
ColumnLayout {
    spacing: 20

    FormSection {
        Layout.fillWidth: true
        title: qsTr("Interface")

        FormField {
            Layout.fillWidth: true
            label: qsTr("Idioma")
            info: qsTr("A interface muda na hora, sem reiniciar. Outros idiomas aparecem aqui quando a tradução deles estiver pronta.")

            TComboBox {
                Layout.fillWidth: true
                model: App.language.available
                textRole: "name"
                valueRole: "code"
                // Depende de count: a lista chega depois do primeiro cálculo.
                currentIndex: count > 0 ? indexOfValue(App.language.current) : -1
                Accessible.name: qsTr("Idioma da interface")
                onActivated: App.language.setLanguage(currentValue)
            }
        }
    }
}
