pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Seções das Configurações, agrupadas como no mockup. As que ainda não existem ficam
// desligadas com a etapa em que entram.
Rectangle {
    id: nav

    property string current
    signal chosen(string key)

    // available: false = etapa futura (o comentário de cada uma está em `stage`).
    readonly property var groups: [
        { title: qsTr("Projeto"), items: [
            { key: "geral", label: qsTr("Geral"), available: true },
            { key: "video", label: qsTr("Vídeo e saída"), available: true },
            { key: "audio", label: qsTr("Áudio"), available: true },
            { key: "transicoes", label: qsTr("Transições"), available: true } ] },
        { title: qsTr("Saída"), items: [
            { key: "transmissao", label: qsTr("Transmissão"), available: true },
            { key: "contas", label: qsTr("Contas conectadas"), available: false, stage: "etapa 4" },
            { key: "gravacao", label: qsTr("Gravação"), available: true },
            { key: "saidas", label: qsTr("Saídas externas e multiview"), available: true } ] },
        { title: qsTr("Controle"), items: [
            { key: "atalhos", label: qsTr("Atalhos e controladores"), available: true },
            { key: "webhooks", label: qsTr("Webhooks"), available: true },
            { key: "api", label: qsTr("API e WebSocket"), available: true },
            { key: "assistente", label: qsTr("Assistente"), available: true } ] },
        { title: qsTr("Organização"), items: [
            { key: "abas", label: qsTr("Abas de inputs"), available: true },
            { key: "presets", label: qsTr("Presets"), available: true } ] },
        { title: qsTr("Extensões"), items: [
            { key: "plugins", label: qsTr("Plugins"), available: true } ] },
        { title: qsTr("4clip"), items: [
            { key: "assinatura", label: qsTr("Assinatura"), available: true },
            { key: "sobre", label: qsTr("Sobre"), available: true } ] }
    ]

    color: Theme.window

    Flickable {
        anchors.fill: parent
        contentHeight: column.implicitHeight + 32
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ColumnLayout {
            id: column
            x: 12
            y: 16
            width: parent.width - 24
            spacing: 2

            Repeater {
                model: nav.groups

                ColumnLayout {
                    id: group
                    required property var modelData
                    required property int index
                    Layout.fillWidth: true
                    Layout.topMargin: index === 0 ? 0 : 14
                    spacing: 2

                    Text {
                        Layout.leftMargin: 10
                        Layout.bottomMargin: 4
                        text: group.modelData.title.toUpperCase()
                        color: Theme.textTertiary
                        font.family: Theme.sans
                        font.pixelSize: 11
                        font.weight: Font.Bold
                        font.letterSpacing: 1.2
                    }

                    Repeater {
                        model: group.modelData.items

                        TButton {
                            required property var modelData
                            readonly property bool isCurrent: modelData.key === nav.current

                            Layout.fillWidth: true
                            implicitHeight: 36
                            textSize: 13
                            alignLeft: true
                            text: modelData.label
                            enabled: modelData.available
                            opacity: enabled ? 1 : 0.45
                            fill: isCurrent ? Theme.selected : "transparent"
                            stroke: isCurrent ? Theme.accent : "transparent"
                            ink: isCurrent ? Theme.selectedText : Theme.textButton
                            onClicked: nav.chosen(modelData.key)
                        }
                    }
                }
            }
        }
    }
}
