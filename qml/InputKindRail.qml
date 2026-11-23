pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Trilho de tipos do diálogo "Adicionar input", agrupado por categoria como no mockup.
// Tipos ainda indisponíveis aparecem esmaecidos, mas podem ser abertos para ver o motivo.
Rectangle {
    id: rail

    property int currentKind: -1
    // Tipo que o tour sugere neste passo (contorno de acento); -1: nenhum.
    property int suggestedKind: -1
    // Tipo de plugin escolhido (quando currentKind é InputKind.Plugin).
    property string currentPlugin: ""
    property string currentType: ""
    signal kindChosen(int kind)
    signal pluginTypeChosen(string plugin, string typeId)

    color: Theme.frame

    // O botão de um tipo (não plugin), para o tour destacá-lo; null se não houver. Lê `count` para
    // um binding se refazer quando a lista de tipos é recriada (troca de idioma).
    function buttonFor(kind) {
        for (let i = 0; i < kindRepeater.count; ++i) {
            const entry = kindRepeater.itemAt(i) as KindEntry
            if (entry && entry.modelData.kind === kind && kind !== InputKind.Plugin)
                return entry.button
        }
        return null
    }

    // Rola o trilho até o botão do tipo ficar à vista (janela baixa, tipo no fim da lista).
    function reveal(kind) {
        const button = buttonFor(kind)
        if (!button)
            return
        const top = button.mapToItem(column, 0, 0).y
        const bottom = top + button.height
        const maxY = Math.max(0, flick.contentHeight - flick.height)
        if (top < flick.contentY)
            flick.contentY = Math.max(0, top)
        else if (bottom > flick.contentY + flick.height)
            flick.contentY = Math.min(maxY, bottom - flick.height)
    }

    component KindEntry: Column {
        required property var modelData
        required property int index
        property Item button: null
    }

    Flickable {
        id: flick
        anchors.fill: parent
        anchors.margins: 10
        contentHeight: column.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}

        Column {
            id: column
            width: parent.width
            spacing: 2

            Repeater {
                id: kindRepeater
                model: App.inputLibrary.kinds

                delegate: KindEntry {
                    id: entry

                    readonly property bool startsCategory: index === 0
                        || App.inputLibrary.kinds[index - 1].category !== modelData.category
                    readonly property bool current: rail.currentKind === modelData.kind
                                                    && modelData.kind !== InputKind.Plugin
                    readonly property bool suggested: rail.suggestedKind === modelData.kind && !current

                    width: column.width
                    spacing: 2
                    button: kindButton

                    Text {
                        visible: entry.startsCategory
                        topPadding: entry.index === 0 ? 4 : 14
                        bottomPadding: 6
                        leftPadding: 8
                        text: entry.modelData.category.toUpperCase()
                        color: Theme.textSecondary
                        font.family: Theme.sans
                        font.pixelSize: 11
                        font.weight: Font.Bold
                        font.letterSpacing: 1.2
                    }

                    TButton {
                        id: kindButton
                        width: parent.width
                        implicitHeight: 36
                        alignLeft: true
                        leftPadding: 10
                        textSize: 13
                        text: entry.modelData.name
                        subtitle: entry.modelData.available ? "" : qsTr("indisponível")
                        fill: entry.current ? Theme.selected : "transparent"
                        stroke: entry.current || entry.suggested ? Theme.accent : "transparent"
                        ink: entry.current ? Theme.selectedText : (entry.modelData.available ? Theme.textButton : Theme.textTertiary)
                        onClicked: rail.kindChosen(entry.modelData.kind)
                    }
                }
            }

            // Tipos dos plugins ativos (ex.: Hinário, do Meu Hinário).
            Text {
                visible: App.plugins.inputTypes.length > 0
                topPadding: 14
                bottomPadding: 6
                leftPadding: 8
                text: qsTr("Plugins").toUpperCase()
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 11
                font.weight: Font.Bold
                font.letterSpacing: 1.2
            }

            Repeater {
                model: App.plugins.inputTypes

                delegate: TButton {
                    id: pluginEntry
                    required property var modelData
                    readonly property bool current: rail.currentKind === InputKind.Plugin
                                                    && rail.currentPlugin === modelData.plugin
                                                    && rail.currentType === modelData.typeId

                    width: column.width
                    implicitHeight: 36
                    alignLeft: true
                    leftPadding: 10
                    textSize: 13
                    text: modelData.name
                    subtitle: modelData.pluginName
                    fill: current ? Theme.selected : "transparent"
                    stroke: current ? Theme.accent : "transparent"
                    ink: current ? Theme.selectedText : Theme.textButton
                    onClicked: rail.pluginTypeChosen(modelData.plugin, modelData.typeId)
                }
            }
        }
    }
}
