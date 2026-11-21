pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Lista de abas da tela de Abas: "Todos" (fixa) e as abas do preset, com cor e contagem.
ColumnLayout {
    id: list

    property string selected: ""
    signal chosen(string key)

    spacing: 4

    Text {
        Layout.bottomMargin: 4
        text: qsTr("Abas").toUpperCase()
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 11
        font.weight: Font.Bold
        font.letterSpacing: 1.2
    }

    TabRow {
        Layout.fillWidth: true
        label: qsTr("Todos")
        dotColor: Theme.textTertiary
        count: App.inputs.count
        current: list.selected === ""
        onClicked: list.chosen("")
    }

    Repeater {
        model: App.groups

        TabRow {
            // Os papéis do modelo têm o mesmo nome das propriedades do TabRow: lidos via `model`.
            required property var model

            Layout.fillWidth: true
            label: model.label
            dotColor: model.dotColor
            count: model.count
            current: list.selected === model.key
            onClicked: list.chosen(model.key)
        }
    }

    TButton {
        Layout.fillWidth: true
        Layout.topMargin: 6
        implicitHeight: 36
        text: qsTr("+ Nova aba")
        onClicked: list.chosen(App.groupLibrary.create())
    }

    // Abas automáticas por tipo de input (SmartTabs); ficam no preset.
    TSwitchRow {
        Layout.fillWidth: true
        Layout.topMargin: 10
        title: qsTr("Abas inteligentes")
        info: qsTr("Agrupar automaticamente por tipo (Câmeras, Mídia, Igreja). Aparecem depois das suas abas.")
        checked: App.smartTabs.enabled
        onToggled: on => App.smartTabs.enabled = on
    }

    component TabRow: TButton {
        id: row

        property string label
        property color dotColor
        property int count
        property bool current

        implicitHeight: 36
        alignLeft: true
        leftPadding: 30
        text: row.label.length > 0 ? row.label : qsTr("Sem nome")
        subtitle: ""
        fill: row.current ? Theme.selected : "transparent"
        stroke: row.current ? Theme.accent : "transparent"
        ink: row.current ? Theme.selectedText : Theme.text
        Accessible.name: qsTr("%1, %2 inputs").arg(text).arg(row.count)

        Rectangle {
            x: 12
            anchors.verticalCenter: parent.verticalCenter
            width: 10
            height: 10
            radius: 5
            color: row.dotColor
        }
        Text {
            anchors.right: parent.right
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            text: row.count
            color: Theme.textTertiary
            font.family: Theme.mono
            font.pixelSize: 12
        }
    }
}
