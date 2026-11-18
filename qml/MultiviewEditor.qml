pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Seção MULTIVIEW das Saídas: layout, prévia (clique num quadro para trocar a fonte) e o
// que aparece por cima dos quadros.
Rectangle {
    id: editor

    property int selected: 0
    readonly property OutputLabels labels: OutputLabels {}
    readonly property var multiview: App.multiview

    implicitHeight: content.implicitHeight + 32
    radius: Theme.radiusCard
    color: Theme.card
    border.color: Theme.cardBorder

    ColumnLayout {
        id: content
        anchors.fill: parent
        anchors.margins: 16
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 3
                SectionTitle { text: qsTr("Multiview") }
                Text {
                    Layout.fillWidth: true
                    text: qsTr("Uma tela com várias fontes ao mesmo tempo, para a equipe acompanhar tudo. Clique num quadro para trocar a fonte.")
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }

            Repeater {
                model: [{ id: "2x2", label: "2×2" }, { id: "3x3", label: "3×3" }, { id: "1+7", label: "1+7" }]
                TChoiceButton {
                    required property var modelData
                    Layout.alignment: Qt.AlignBottom
                    text: modelData.label
                    chosen: editor.multiview.layout === modelData.id
                    Accessible.name: qsTr("Layout %1").arg(modelData.label)
                    onClicked: {
                        editor.selected = 0
                        editor.multiview.setLayout(modelData.id)
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 16

            MultiviewGrid {
                Layout.fillWidth: true
                Layout.preferredHeight: width * 9 / 16
                Layout.alignment: Qt.AlignTop
                selectable: true
                selectedIndex: editor.selected
                onPicked: index => editor.selected = index

                MultiviewClock {
                    anchors.top: parent.top
                    anchors.right: parent.right
                    anchors.margins: 10
                    visible: editor.multiview.clock
                }
            }

            MultiviewOptions {
                Layout.fillWidth: false
                Layout.preferredWidth: 260
                Layout.alignment: Qt.AlignTop
                selected: editor.selected
                labels: editor.labels
            }
        }
    }

    component SectionTitle: Text {
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 11
        font.weight: Font.Bold
        font.letterSpacing: 1.2
        font.capitalization: Font.AllUppercase
    }
}
