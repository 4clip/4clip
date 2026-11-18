import QtQuick
import QtQuick.Layouts

// Destino das gravações deste preset: o deste computador (padrão), outro destino ou nenhum (ex.:
// um ensaio que não precisa subir). Fica no preset (App.recording), não neste computador. Se o
// destino escolhido aqui não está pronto, as gravações do preset não sobem: o aviso diz o que falta.
FormField {
    id: field

    required property CloudSettingsController cloud
    readonly property string chosen: App.recording.settings.cloudDestination || ""
    // Só o destino escolhido aqui: o deste computador já tem o aviso no alto do cartão.
    readonly property bool ownDestination: chosen.length > 0 && chosen !== "none"
    readonly property string problem: ownDestination ? (cloud.destinationProblems[chosen] || "") : ""

    label: qsTr("Destino deste preset")
    info: qsTr("Guardado no preset. Use para mandar um evento para outro destino ou para não enviar as gravações dele.")
    status: field.problem.length > 0 ? qsTr("As gravações deste preset não vão subir: %1").arg(field.problem) : ""
    statusIsWarning: field.problem.length > 0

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
