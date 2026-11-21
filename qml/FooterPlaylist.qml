pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Playlist do rodapé (como a do vMix): inputs que vão ao ar sozinhos, cada um pelo seu tempo,
// com a mesma transição. Abre por cima do botão Playlist; quem toca é App.playlist (as regras
// estão no PlaylistController). O mockup só tem o botão: o painel segue o estilo dos menus
// do rodapé (ChannelBusesMenu, RundownAddMenu).
Popup {
    id: panel

    // Quick Play, corte seco e os botões de transição do painel, pelo nome.
    readonly property var transitionChoices: [
        { id: "", name: qsTr("Quick Play (a do input)") },
        { id: "Cut", name: qsTr("Corte seco") }
    ].concat(App.switcher.transitions.map(button => ({ id: button.name, name: button.name })))

    width: 420
    padding: 12
    margins: 8 // nunca sai da janela
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    ModalTracker { watched: panel }

    // Capturas: --open=playlist abre o painel (o laço do --open fica no Main.qml).
    Component.onCompleted: if (Qt.application.arguments.indexOf("--open=playlist") >= 0) Qt.callLater(open)

    background: Rectangle {
        radius: Theme.radiusCard
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    contentItem: ColumnLayout {
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: qsTr("Playlist")
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 15
                font.weight: Font.DemiBold
            }
            InfoTip {
                text: qsTr("Os inputs vão ao ar sozinhos, na ordem da lista, cada um pelo seu tempo. A grade continua livre enquanto a Playlist toca.")
            }
            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignRight
                text: App.playlist.running && App.playlist.currentIndex >= 0
                      ? qsTr("Item %1 de %2 · troca em %3").arg(App.playlist.currentIndex + 1)
                            .arg(App.playlist.count).arg(App.playlist.remainingText)
                      : ""
                color: Theme.accentText
                font.family: Theme.mono
                font.pixelSize: 11
                elide: Text.ElideLeft
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            FormField {
                Layout.fillWidth: true
                label: qsTr("Transição")
                TComboBox {
                    Layout.fillWidth: true
                    model: panel.transitionChoices
                    currentIndex: count > 0 ? Math.max(0, indexOfValue(App.playlist.transition)) : -1
                    Accessible.name: qsTr("Transição entre os itens da Playlist")
                    onActivated: index => App.playlist.transition = valueAt(index)
                }
            }
            TSwitchRow {
                Layout.preferredWidth: 150
                Layout.alignment: Qt.AlignBottom
                color: "transparent"
                title: qsTr("Repetir")
                checked: App.playlist.loop
                onToggled: on => App.playlist.loop = on
            }
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(6 * 44, contentHeight)
            visible: App.playlist.count > 0
            clip: true
            spacing: 4
            model: App.playlist.items
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}

            delegate: FooterPlaylistRow {
                width: ListView.view.width
                total: App.playlist.count
            }
        }

        Text {
            Layout.fillWidth: true
            visible: App.playlist.count === 0
            text: qsTr("Adicione os inputs na ordem em que vão ao ar.")
            color: Theme.textTertiary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            TComboBox {
                Layout.fillWidth: true
                implicitHeight: 36
                model: App.inputs
                textRole: "name"
                valueRole: "inputId"
                displayText: qsTr("+ Adicionar input")
                enabled: App.playlist.canAdd && App.inputs.count > 0
                Accessible.name: qsTr("Adicionar input à Playlist")
                onActivated: index => App.playlist.addInput(valueAt(index))
            }
            TButton {
                implicitHeight: 36
                text: qsTr("Próximo")
                enabled: App.playlist.running
                Accessible.name: qsTr("Pular para o próximo item da Playlist")
                onClicked: App.playlist.next()
            }
            TButton {
                implicitHeight: 36
                text: App.playlist.running ? qsTr("Parar") : qsTr("Iniciar")
                enabled: App.playlist.running || App.playlist.count > 0
                fill: App.playlist.running ? Theme.dangerBg : Theme.primary
                stroke: App.playlist.running ? Theme.program : Theme.primary
                ink: App.playlist.running ? Theme.dangerText : Theme.textOnPrimary
                onClicked: App.playlist.running ? App.playlist.stop() : App.playlist.start()
            }
        }
    }
}
