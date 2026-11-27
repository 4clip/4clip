import QtQuick
import QtQuick.Layouts

// Avisos do aparelho escolhido no popover do canal (nunca bloqueiam): o mesmo som já entra no
// Master por outro canal, e risco de microfonia com o microfone embutido.
ColumnLayout {
    id: warnings

    property string device
    property int mixes: 1
    property int exceptRow: -1

    readonly property string sameSource: device.length > 0 ? App.audioChannelChecks.sameSource(device, mixes, exceptRow) : ""
    readonly property bool feedback: device.length > 0 && App.audioChannelChecks.feedbackRisk(device)

    spacing: 6
    visible: sameSource.length > 0 || feedback

    WarningNote {
        Layout.fillWidth: true
        visible: warnings.sameSource.length > 0
        text: qsTr("Este som já entra no canal %1. O volume dobra e pode dar eco. Tire o M de um dos dois.").arg(warnings.sameSource)
    }
    WarningNote {
        Layout.fillWidth: true
        visible: warnings.feedback
        text: qsTr("Pode dar microfonia: o monitoramento toca nos alto-falantes deste Mac. Use fones.")
    }
}
