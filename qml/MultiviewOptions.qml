pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Coluna ao lado da prévia do multiview: fonte do quadro escolhido e opções de exibição.
ColumnLayout {
    id: options

    property int selected: 0
    property OutputLabels labels
    readonly property var multiview: App.multiview

    spacing: 12

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: cellBox.implicitHeight + 24
        radius: Theme.radiusControl
        color: Theme.panel
        border.color: Theme.cardBorder

        ColumnLayout {
            id: cellBox
            anchors.fill: parent
            anchors.margins: 12
            spacing: 8

            Text {
                text: qsTr("QUADRO %1").arg(options.selected + 1)
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 11
                font.weight: Font.Bold
                font.letterSpacing: 1.2
            }
            Text {
                text: qsTr("Fonte")
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 11
                font.weight: Font.DemiBold
            }
            TComboBox {
                Layout.fillWidth: true
                model: options.labels ? options.labels.sources(options.multiview.sources) : []
                currentIndex: count > 0 ? indexOfValue(options.multiview.cellSources[options.selected] || "") : -1
                Accessible.name: qsTr("Fonte do quadro %1").arg(options.selected + 1)
                onActivated: options.multiview.setCellSource(options.selected, currentValue)
            }
            Text {
                Layout.fillWidth: true
                text: qsTr("Bordas: vermelha = no ar (program), verde = próxima (preview).")
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
        }
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: toggles.implicitHeight + 8
        radius: Theme.radiusControl
        color: Theme.panel
        border.color: Theme.cardBorder

        ColumnLayout {
            id: toggles
            anchors.fill: parent
            anchors.margins: 4
            spacing: 0

            OptionRow {
                option: "clock"
                title: qsTr("Relógio e tempo ao vivo")
                hint: qsTr("Hora atual e há quanto tempo está no ar")
                checked: options.multiview.clock
            }
            OptionRow {
                option: "tally"
                title: qsTr("Bordas de tally")
                hint: qsTr("Vermelho no ar, verde na próxima")
                checked: options.multiview.tally
            }
            OptionRow {
                option: "names"
                title: qsTr("Nomes dos inputs")
                hint: qsTr("Faixa com o nome em cada quadro")
                checked: options.multiview.names
            }
            // TODO(etapa 4): o motor ainda não mede o áudio de cada input separado.
            OptionRow {
                option: "meters"
                title: qsTr("Medidores de áudio")
                hint: qsTr("Barrinhas de volume em cada quadro (em breve)")
                checked: options.multiview.meters
                enabled: false
            }
        }
    }

    component OptionRow: RowLayout {
        id: optionRow
        property string option
        property string title
        property string hint
        property bool checked

        Layout.fillWidth: true
        Layout.margins: 8
        spacing: 10
        opacity: enabled ? 1 : 0.6

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2
            Text {
                text: optionRow.title
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }
            Text {
                Layout.fillWidth: true
                text: optionRow.hint
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
        }
        TSwitch {
            checked: optionRow.checked
            enabled: optionRow.enabled
            Accessible.name: optionRow.title
            onToggled: options.multiview.setOption(optionRow.option, checked)
        }
    }
}
