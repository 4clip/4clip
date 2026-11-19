import QtQuick

// Selo do estado de um plugin da loja: "available" | "installed" | "pending" | "update" |
// "recalled" | "incompatible". Mesmos pares de cor do PluginStatePill (texto conferido em AA
// sobre o fundo nos dois temas): verde = instalado, âmbar = atualização, vermelho = recolhido.
Rectangle {
    id: badge

    property string pluginState: "available"
    readonly property bool good: pluginState === "installed"
    readonly property bool warning: pluginState === "update" || pluginState === "pending"
    readonly property bool danger: pluginState === "recalled"

    visible: pluginState !== "available"
    implicitWidth: label.implicitWidth + 14
    implicitHeight: 20
    radius: 4
    color: good ? Theme.successBg : warning ? Theme.warningBg : danger ? Theme.dangerBg : Theme.frame
    border.color: good ? Theme.successBorder : warning ? Theme.warningBorder : danger ? Theme.dangerBorder : Theme.cardBorder

    Text {
        id: label
        anchors.centerIn: parent
        text: badge.labelFor(badge.pluginState)
        color: badge.good ? Theme.success : badge.warning ? Theme.warningText
             : badge.danger ? Theme.dangerText : Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 10
        font.weight: Font.Bold
    }

    function labelFor(name: string): string {
        switch (name) {
        case "installed": return qsTr("INSTALADO")
        case "pending": return qsTr("ATUALIZAÇÃO PRONTA")
        case "update": return qsTr("ATUALIZAÇÃO")
        case "recalled": return qsTr("RECOLHIDO")
        case "incompatible": return qsTr("INCOMPATÍVEL")
        }
        return ""
    }
}
