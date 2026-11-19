import QtQuick

// Pílula com o estado do processo de um plugin externo:
// "stopped" | "starting" | "running" | "restarting" | "failed".
Rectangle {
    id: pill

    property string processState: "stopped"
    readonly property bool running: processState === "running"
    readonly property bool failed: processState === "failed"
    readonly property bool busy: processState === "starting" || processState === "restarting"

    implicitWidth: label.implicitWidth + 24
    implicitHeight: 24
    radius: height / 2
    color: running ? Theme.successBg : failed ? Theme.dangerBg : busy ? Theme.warningBg : Theme.frame
    border.color: running ? Theme.successBorder : failed ? Theme.dangerBorder : busy ? Theme.warningBorder : Theme.cardBorder

    Text {
        id: label
        anchors.centerIn: parent
        text: pill.labelFor(pill.processState)
        color: pill.running ? Theme.success : pill.failed ? Theme.dangerText : pill.busy ? Theme.warningText : Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 11
        font.weight: Font.DemiBold
    }

    function labelFor(name: string): string {
        switch (name) {
        case "running": return qsTr("Rodando")
        case "starting": return qsTr("Iniciando")
        case "restarting": return qsTr("Reiniciando")
        case "failed": return qsTr("Parou")
        }
        return qsTr("Desligado")
    }
}
