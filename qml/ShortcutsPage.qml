pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Configurações › Atalhos e controladores (design/mockup/Shortcuts): teclas ligadas às funções
// do switcher. Os gerais valem em qualquer preset; os "só neste preset" vão no .4clip.
ColumnLayout {
    id: page

    property string query: ""
    property bool editing: false

    readonly property var visibleShortcuts: App.shortcuts.shortcuts.filter(item => {
        const text = (item.keysText + " " + item.actionLabel + " " + item.targetText).toLowerCase()
        return query.trim().length === 0 || text.indexOf(query.trim().toLowerCase()) >= 0
    })

    function edit(shortcut) {
        editor.edit(shortcut)
        editing = true
    }

    spacing: 20

    Component.onDestruction: App.shortcuts.cancelRecording()

    Column {
        Layout.fillWidth: true
        spacing: 4
        Text {
            text: qsTr("Atalhos e controladores")
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 20
            font.weight: Font.DemiBold
        }
        Text {
            width: parent.width
            text: qsTr("Ligue teclas e pads MIDI às funções do 4clip. As teclas funcionam com a janela do 4clip em primeiro plano, fora de campos de texto; os pads, mesmo com o 4clip em segundo plano. Aperte ? na tela principal para ver a lista.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }
    }

    PresetPartNotice {
        Layout.fillWidth: true
        part: "shortcuts"
        text: qsTr("Este preset não guarda os atalhos: os marcados como só deste preset não vão para o arquivo ao salvar.")
    }

    ShortcutEditor {
        id: editor
        visible: page.editing
        Layout.fillWidth: true
        onFinished: page.editing = false
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 10

        TTextField {
            Layout.fillWidth: true
            placeholderText: qsTr("Buscar tecla, pad ou função")
            text: page.query
            onTextEdited: page.query = text
            Accessible.name: qsTr("Buscar atalho")
        }
        Text {
            text: page.visibleShortcuts.length === 1 ? qsTr("1 atalho")
                                                     : qsTr("%1 atalhos").arg(page.visibleShortcuts.length)
            color: Theme.textTertiary
            font.family: Theme.sans
            font.pixelSize: 12
        }
        TButton {
            text: qsTr("+ Novo atalho")
            fill: Theme.primary
            stroke: Theme.primary
            enabled: !page.editing
            onClicked: page.edit(null)
        }
    }

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 2

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 102 // os dois botões da linha (36 + 36), espaços e margem
            spacing: 12
            Repeater {
                model: [{ text: qsTr("TECLA OU CONTROLE"), width: 200 }, { text: qsTr("FUNÇÃO"), width: 220 },
                        { text: qsTr("INPUT ALVO"), width: -1 }, { text: qsTr("VALE EM"), width: 90 }]
                Text {
                    required property var modelData
                    Layout.preferredWidth: modelData.width
                    Layout.fillWidth: modelData.width < 0
                    text: modelData.text
                    color: Theme.textTertiary
                    font.family: Theme.sans
                    font.pixelSize: 11
                    font.weight: Font.Bold
                    font.letterSpacing: 1
                }
            }
        }

        Repeater {
            model: page.visibleShortcuts
            ShortcutRow {
                required property var modelData
                Layout.fillWidth: true
                shortcut: modelData
                removable: !page.editing
                onEditRequested: page.edit(modelData)
                onRemoveRequested: App.shortcuts.remove(modelData.id)
            }
        }

        Text {
            visible: page.visibleShortcuts.length === 0
            Layout.fillWidth: true
            Layout.topMargin: 12
            text: page.query.trim().length > 0
                  ? qsTr("Nenhum atalho para “%1”. Use “+ Novo atalho” para criar um.").arg(page.query)
                  : qsTr("Nenhum atalho ainda. Use “+ Novo atalho” para criar um.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }
    }

    ControllersSection {
        Layout.fillWidth: true
    }

    RowLayout {
        Layout.fillWidth: true
        TButton {
            text: qsTr("Restaurar padrões")
            enabled: !page.editing
            onClicked: App.shortcuts.restoreDefaults()
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("Volta os atalhos gerais aos de fábrica. Os do preset ficam como estão.")
            color: Theme.textTertiary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
    }
}
