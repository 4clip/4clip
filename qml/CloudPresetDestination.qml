import QtQuick
import QtQuick.Layouts

// Destino das gravações deste preset: o deste computador (padrão), outro destino ou nenhum (ex.:
// um ensaio que não precisa subir). Fica no preset (App.recording), não neste computador.
FormField {
    id: field

    readonly property string chosen: App.recording.settings.cloudDestination || ""

    label: qsTr("Destino deste preset")
    info: qsTr("Guardado no preset. Use para mandar um evento para outro destino ou para não enviar as gravações dele.")

    TComboBox {
        Layout.fillWidth: true
        model: [{ id: "", name: qsTr("O deste computador") },
                { id: "s3", name: qsTr("S3 e compatíveis") },
                { id: "drive", name: qsTr("Google Drive") },
                { id: "none", name: qsTr("Não enviar as gravações deste preset") }]
        currentIndex: count > 0 ? Math.max(0, indexOfValue(field.chosen)) : -1
        Accessible.name: qsTr("Destino deste preset")
        onActivated: App.recording.update({ cloudDestination: currentValue })
    }
}
