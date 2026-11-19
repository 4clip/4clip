pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Quais inputs ficam na aba: um item por input, com os pontinhos das abas em que ele está.
// Na aba "Todos" (groupKey vazio) a lista só mostra, não marca.
ColumnLayout {
    id: members

    property string groupKey
    property int revision: 0
    readonly property bool locked: groupKey.length === 0
    // `revision >= 0` só cria a dependência: o valor é relido quando alguém muda de aba.
    readonly property int memberCount: revision >= 0 && !locked ? App.inputs.countInGroup(groupKey) : App.inputs.count

    spacing: 6

    Text {
        Layout.fillWidth: true
        text: qsTr("%1 de %2 inputs nesta aba").arg(members.memberCount).arg(App.inputs.count)
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
    }

    Repeater {
        model: App.inputs

        Rectangle {
            id: item
            required property int inputId
            required property int number
            required property string name
            required property string detail
            readonly property bool member: members.locked
                                           || (members.revision >= 0 && App.groupLibrary.isMember(members.groupKey, inputId))

            Layout.fillWidth: true
            implicitHeight: 44
            radius: Theme.radiusControl
            color: member ? Theme.card : Theme.panel
            border.color: Theme.cardBorder
            activeFocusOnTab: !members.locked
            Accessible.role: Accessible.CheckBox
            Accessible.name: name
            Accessible.checked: member

            function toggle() {
                if (!members.locked)
                    App.groupLibrary.setMember(members.groupKey, inputId, !member)
            }
            Keys.onSpacePressed: toggle()

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 10

                Rectangle {
                    implicitWidth: 18
                    implicitHeight: 18
                    radius: 4
                    color: item.member ? (members.locked ? Theme.button : Theme.primary) : Theme.field
                    border.color: item.member ? Theme.accent : Theme.fieldBorder
                    Text {
                        anchors.centerIn: parent
                        visible: item.member
                        text: "✓"
                        color: Theme.textOnPrimary
                        font.pixelSize: 12
                    }
                }
                Text {
                    text: item.number
                    color: Theme.textTertiary
                    font.family: Theme.mono
                    font.pixelSize: 12
                }
                Column {
                    Layout.fillWidth: true
                    Text {
                        width: parent.width
                        text: item.name
                        color: Theme.text
                        font.family: Theme.sans
                        font.pixelSize: 13
                        elide: Text.ElideRight
                    }
                    Text {
                        width: parent.width
                        text: item.detail
                        color: Theme.textTertiary
                        font.family: Theme.sans
                        font.pixelSize: 11
                        elide: Text.ElideRight
                    }
                }
                Row {
                    spacing: 4
                    Repeater {
                        model: members.revision >= 0 ? App.groupLibrary.colorsOf(item.inputId) : []
                        Rectangle {
                            required property color modelData
                            width: 8
                            height: 8
                            radius: 4
                            color: modelData
                        }
                    }
                }
            }

            TapHandler { onTapped: item.toggle() }
            Rectangle {
                anchors.fill: parent
                radius: parent.radius
                color: "transparent"
                border.color: Theme.accentText
                border.width: 2
                visible: item.activeFocus
            }
        }
    }

    Text {
        Layout.fillWidth: true
        Layout.topMargin: 4
        text: qsTr("Os pontinhos coloridos mostram em quais abas cada input está.")
        color: Theme.textTertiary
        font.family: Theme.sans
        font.pixelSize: 12
    }
}
