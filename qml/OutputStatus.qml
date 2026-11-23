import QtQuick
import QtQuick.Layouts

// Coluna SITUAÇÃO da tabela de saídas: bolinha colorida e o que está acontecendo.
RowLayout {
    id: root

    property string status
    property string sourceKind
    property string destinationKind
    property string screenName
    property int screenWidth
    property int screenHeight
    property int refreshRate
    property int conflictWith
    property string networkName
    // Status "unavailable": por que o motor não faz o destino ("ndiMissing", "ndiIncomplete").
    property string reasonKey

    readonly property bool working: ["fullscreen", "window", "live"].indexOf(status) >= 0
    readonly property bool problem: ["disconnected", "inUse", "unavailable", "failed", "noSecondScreen"].indexOf(status) >= 0

    spacing: 6

    function text() {
        switch (status) {
        case "off": return qsTr("Desligada")
        case "fullscreen": return qsTr("%1 · %2×%3 · %4 Hz").arg(screenName).arg(screenWidth).arg(screenHeight).arg(refreshRate)
        case "window": return qsTr("Numa janela no monitor do Take")
        case "noSecondScreen": return qsTr("Sem segundo monitor: abriu numa janela")
        case "starting": return qsTr("Iniciando…")
        case "live": return liveText()
        case "failed": return qsTr("Não iniciou")
        case "disconnected": return qsTr("Monitor desconectado")
        case "inUse": return qsTr("Monitor já usado pela Saída %1").arg(conflictWith)
        default:
            if (sourceKind === "multiview")
                return qsTr("O multiview só vai para um monitor")
            return sourceKind === "none" ? qsTr("Tela preta: nada é enviado") : unavailableText()
        }
    }

    function unavailableText() {
        switch (reasonKey) {
        case "ndiMissing": return qsTr("O NDI não está instalado neste computador")
        case "ndiIncomplete": return qsTr("Versão do NDI antiga demais: atualize o NDI Tools")
        default: return qsTr("Indisponível neste computador")
        }
    }

    function liveText() {
        if (destinationKind === "ndi")
            return qsTr("Visível na rede como %1").arg(networkName)
        if (destinationKind === "vcam")
            return qsTr("Aparece como “%1”").arg(networkName)
        return qsTr("No ar")
    }

    Rectangle {
        Layout.preferredWidth: 6
        Layout.preferredHeight: 6
        radius: 3
        color: root.working ? Theme.preview : root.problem ? Theme.warning
             : root.status === "starting" ? Theme.accent : Theme.textTertiary
    }

    Text {
        Layout.fillWidth: true
        text: root.text()
        color: root.status === "off" ? Theme.textSecondary : root.problem ? Theme.warning : Theme.textButton
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
        maximumLineCount: 2
        elide: Text.ElideRight
    }
}
