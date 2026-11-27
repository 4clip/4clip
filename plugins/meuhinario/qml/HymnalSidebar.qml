pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import FourclipUi

// Coluna "Hinários" da janela Hinário: Todos, Favoritos e os hinários da conta (o escolhido filtra
// a busca) e, embaixo, a última sincronização.
Rectangle {
    id: root

    required property var account
    required property var browser

    color: Theme.frame

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 2

        Text {
            Layout.bottomMargin: 6
            text: qsTr("HINÁRIOS")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.Bold
            font.letterSpacing: 1.2
        }

        Repeater {
            model: [{ id: 0, name: qsTr("Todos") }, { id: -1, name: qsTr("Favoritos") }]
                   .concat(root.account.hymnals)

            TButton {
                required property var modelData
                readonly property bool current: root.browser.hymnal === modelData.id
                Layout.fillWidth: true
                readonly property string description: modelData.description ?? ""
                readonly property bool unavailable: modelData.offline === false && !root.account.online
                implicitHeight: subtitle.length > 0 ? 46 : 34
                alignLeft: true
                text: modelData.name
                // A descrição separa hinários de mesmo nome; sem internet, o aviso vem junto.
                subtitle: unavailable ? (description.length > 0 ? qsTr("%1 · sem internet").arg(description)
                                                                : qsTr("sem internet"))
                                      : description
                fill: current ? Theme.selected : "transparent"
                stroke: current ? Theme.accent : "transparent"
                onClicked: root.browser.hymnal = modelData.id
            }
        }
        Item { Layout.fillHeight: true }
        Text {
            Layout.fillWidth: true
            text: root.account.syncText
            color: root.account.online ? Theme.textTertiary : Theme.warning
            font.family: Theme.sans
            font.pixelSize: 11
            wrapMode: Text.WordWrap
        }
    }
}
