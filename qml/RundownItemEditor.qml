pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Janela de edição de um item da Programação (lápis do cartão ou botão direito): hora em que
// entra no ar, quanto tempo fica, duração prevista e overlays que entram com ele. Nada aqui
// mexe no ar: tudo vale quando o item for ao ar (as regras estão em App.rundown).
RundownEditorFrame {
    id: editor

    property int itemId: 0
    property var details: ({})
    property var overlayChoices: []

    function openFor(id: int) {
        itemId = id
        refresh()
        open()
    }

    // Lê de novo depois de cada mudança; o item apagado fecha a janela.
    function refresh() {
        details = itemId > 0 ? App.rundown.details.item(itemId) : ({})
        overlayChoices = [{ id: -1, name: qsTr("Nenhum") }].concat(App.rundown.details.overlayChoices(itemId))
        if (opened && details.itemId === undefined)
            close()
    }

    title: editor.details.title ?? ""
    subtitle: qsTr("Na programação: %1–%2").arg(editor.details.plannedStart ?? "").arg(editor.details.plannedEnd ?? "")

    Connections {
        target: App.rundown
        function onChanged() { editor.refresh() }
    }

    RundownTimeField {
        Layout.fillWidth: true
        label: qsTr("Entra no ar às")
        info: qsTr("Na hora marcada, o item vai ao ar sozinho. Deixe vazio para seguir a ordem da programação.")
        placeholder: qsTr("Segue a programação")
        invalidText: qsTr("Use horas e minutos, como 18:00.")
        value: editor.details.startTime ?? ""
        commit: text => App.rundown.details.setItemStartTime(editor.itemId, text)
    }

    RundownTimeField {
        Layout.fillWidth: true
        format: RundownTimeField.Format.Duration
        label: qsTr("Fica no ar por")
        info: qsTr("Quando o tempo acaba, o próximo item da programação vai ao ar. Deixe vazio para o item ficar no ar até você trocar (bom para câmeras).")
        placeholder: qsTr("Até você trocar")
        invalidText: qsTr("Use minutos e segundos, como 5:00, ou só os minutos.")
        value: editor.details.airLimit ?? ""
        commit: text => App.rundown.details.setItemAirLimit(editor.itemId, text)
    }

    RundownTimeField {
        Layout.fillWidth: true
        // Mídia com duração conhecida e tempo no ar já dizem quanto o item dura.
        visible: editor.details.hasMedia === false && (editor.details.airLimit ?? "").length === 0
        format: RundownTimeField.Format.Duration
        label: qsTr("Duração prevista")
        info: qsTr("Só para calcular os horários da programação: não tira o item do ar.")
        invalidText: qsTr("Use minutos e segundos, como 4:30.")
        value: editor.details.plannedDuration ?? ""
        commit: text => App.rundown.details.setItemPlannedDuration(editor.itemId, text)
    }

    FormSection {
        Layout.fillWidth: true
        Layout.topMargin: 4
        title: qsTr("Overlays quando entrar no ar")
        info: qsTr("Ligam no canal quando este item vai ao ar e desligam quando ele sai. Escolher aqui não muda nada no ar agora.")

        Repeater {
            model: App.overlays.channelCount // os mesmos canais do switcher

            delegate: RowLayout {
                id: overlayRow

                required property int index
                readonly property int chosen: (editor.details.overlays ?? [])[index] ?? -1

                Layout.fillWidth: true
                spacing: 10

                Text {
                    Layout.preferredWidth: 36
                    text: qsTr("OV%1").arg(overlayRow.index + 1)
                    color: Theme.textSecondary
                    font.family: Theme.mono
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                }
                TComboBox {
                    Layout.fillWidth: true
                    model: editor.overlayChoices
                    currentIndex: Math.max(0, editor.overlayChoices.findIndex(choice => choice.id === overlayRow.chosen))
                    Accessible.name: qsTr("Overlay %1 deste item").arg(overlayRow.index + 1)
                    onActivated: index => App.rundown.details.setItemOverlay(editor.itemId, overlayRow.index, valueAt(index))
                }
            }
        }
    }

    footerLeft: [
        TButton {
            implicitHeight: 40
            text: qsTr("Tirar da programação")
            fill: Theme.dangerBg
            stroke: Theme.program
            ink: Theme.dangerText
            onClicked: App.rundown.remove(editor.itemId)
        }
    ]
}
