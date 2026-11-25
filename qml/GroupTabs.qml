pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Abas de inputs (como as abas do vMix). Um input pode estar em várias abas.
// "Todos" é a ausência de filtro; as demais vêm de App.groups e, depois delas, as abas
// inteligentes de App.smartTabs (por tipo de input: não recebem cartões nem se editam).
// Soltar cartões da grade numa aba põe esses inputs nela (em "Todos" não faz nada).
// O arraste leva os ids nas chaves: "fourclip/inputs" e um "fourclip/input/<id>" por cartão.
RowLayout {
    id: root

    // Editar as abas, já na aba `key` (duplo clique numa aba, ou o "+" na aba atual).
    signal manageRequested(string key)

    spacing: 6

    readonly property string dragKey: "fourclip/inputs"
    readonly property string inputKeyPrefix: "fourclip/input/"

    function droppedIds(keys: list<string>): list<int> {
        return keys.filter(k => k.startsWith(root.inputKeyPrefix))
                   .map(k => parseInt(k.slice(root.inputKeyPrefix.length)))
    }

    function addToGroup(key: string, keys: list<string>) {
        for (const id of root.droppedIds(keys))
            App.groupLibrary.setMember(key, id, true)
    }

    component Tab: TButton {
        id: tab

        required property string key
        required property string label
        required property color dotColor
        required property int count
        // "Todos" e as abas do operador abrem a edição no duplo clique; as inteligentes, não.
        property bool editable: true
        readonly property bool current: App.currentGroup === key
        readonly property bool dropping: dropArea.containsDrag

        implicitHeight: 30
        leftPadding: 10
        rightPadding: 10
        fill: current || dropping ? Theme.selected : Theme.button
        stroke: current || dropping ? Theme.accent : Theme.fieldBorder
        Accessible.name: count === 1 ? qsTr("Aba %1, 1 input").arg(label) : qsTr("Aba %1, %2 inputs").arg(label).arg(count)
        Accessible.description: editable ? qsTr("Clique duas vezes para editar a aba") : ""
        onClicked: App.currentGroup = key
        onDoubleClicked: root.manageRequested(editable ? key : "")

        DropArea {
            id: dropArea
            anchors.fill: parent
            enabled: tab.editable && tab.key !== ""
            keys: [root.dragKey]
            onDropped: drop => {
                root.addToGroup(tab.key, drop.keys)
                drop.accept(Qt.CopyAction)
            }
        }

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
                color: tab.current ? Theme.selectedText : Theme.textButton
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

    Repeater {
        model: App.smartTabs

        delegate: Tab { editable: false }
    }

    TButton {
        implicitWidth: 30
        implicitHeight: 30
        leftPadding: 0
        rightPadding: 0
        text: "+"
        textSize: 15
        Accessible.name: qsTr("Gerenciar abas")
        onClicked: root.manageRequested(App.currentUserGroup)
    }
}
