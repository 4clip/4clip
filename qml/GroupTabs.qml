pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Abas de inputs (como as abas do vMix). Um input pode estar em várias abas.
// "Todos" é a ausência de filtro; as demais vêm de App.groups.
RowLayout {
    id: root

    // Editar as abas, já na aba `key` (duplo clique numa aba, ou o "+" na aba atual).
    signal manageRequested(string key)

    spacing: 6

    component Tab: TButton {
        id: tab

        required property string key
        required property string label
        required property color dotColor
        required property int count
        readonly property bool current: App.currentGroup === key

        implicitHeight: 30
        leftPadding: 10
        rightPadding: 10
        fill: current ? Theme.selected : Theme.button
        stroke: current ? Theme.accent : Theme.fieldBorder
        Accessible.name: qsTr("Aba %1, %n input(s)", "", count).arg(label)
        Accessible.description: qsTr("Clique duas vezes para editar a aba")
        onClicked: App.currentGroup = key
        onDoubleClicked: root.manageRequested(key)

        contentItem: Row {
            spacing: 7

            Rectangle {
                width: 8
                height: 8
                radius: 2
                anchors.verticalCenter: parent.verticalCenter
                color: tab.dotColor
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: tab.label
                color: tab.current ? "#FFFFFF" : Theme.textButton
                font.family: Theme.sans
                font.pixelSize: 12
                font.weight: Font.DemiBold
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: tab.count
                color: Theme.textTertiary
                font.family: Theme.mono
                font.pixelSize: 11
            }
        }
    }

    Tab {
        key: ""
        label: qsTr("Todos")
        dotColor: Theme.textSecondary
        count: App.inputs.count
    }

    Repeater {
        model: App.groups

        delegate: Tab {}
    }

    TButton {
        implicitWidth: 30
        implicitHeight: 30
        leftPadding: 0
        rightPadding: 0
        text: "+"
        textSize: 15
        Accessible.name: qsTr("Gerenciar abas")
        onClicked: root.manageRequested(App.currentGroup)
    }
}
