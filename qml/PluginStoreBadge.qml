import QtQuick

// Selo do estado de um plugin da loja: "available" | "installed" | "update" | "recalled" |
// "incompatible". Verde = instalado, âmbar = atualização, vermelho = recolhido.
Rectangle {
    id: badge

    property string pluginState: "available"

    visible: pluginState !== "available"
    implicitWidth: label.implicitWidth + 14
    implicitHeight: 20
    radius: 4
    color: pluginState === "installed" ? Theme.preview
         : pluginState === "update" ? Theme.warning
         : pluginState === "recalled" ? Theme.program
         : Theme.frame
    border.color: pluginState === "incompatible" ? Theme.cardBorder : color

    Text {
        id: label
        anchors.centerIn: parent
        text: badge.labelFor(badge.pluginState)
        color: badge.pluginState === "incompatible" ? Theme.textSecondary : "#FFFFFF"
        font.family: Theme.sans
        font.pixelSize: 10
        font.weight: Font.Bold
    }

    function labelFor(name: string): string {
        switch (name) {
        case "installed": return qsTr("INSTALADO")
        case "update": return qsTr("ATUALIZAÇÃO")
        case "recalled": return qsTr("RECOLHIDO")
        case "incompatible": return qsTr("INCOMPATÍVEL")
        }
        return ""
    }
}
