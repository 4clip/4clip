pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// "Fontes NDI na rede" (AddNetwork.dc.html, aba NDI): as fontes que o App.ndiSources achou, com
// rádio, nome, descrição e IP. A coluna de formato do mockup fica de fora: a procura não diz a
// resolução sem conectar (o vídeo que chega aparece na prévia). A fonte escolhida que não está
// na lista (input editado com a câmera desligada) aparece no topo, marcada como fora da rede.
ColumnLayout {
    id: root

    property InputDraftState form
    readonly property var sources: App.ndiSources.sources
    readonly property int count: sources.count
    readonly property string chosen: form.setting("ndiName", "")
    // A rede já teve tempo de responder: antes disso, ausência não quer dizer nada.
    readonly property bool searched: App.ndiSources.searched
    // A fonte escolhida não está na lista (ler `count` refaz a conta quando a lista muda). Só
    // vira "fora da rede" depois de `searched`; antes, a linha mostra só o nome.
    readonly property bool chosenAbsent: chosen.length > 0 && count >= 0 && !sources.contains(chosen)
    readonly property bool chosenMissing: searched && chosenAbsent
    readonly property int addressWidth: 128

    spacing: 10

    RowLayout {
        Layout.fillWidth: true
        spacing: 10

        ColumnLayout {
            spacing: 3

            Text {
                text: qsTr("FONTES NDI NA REDE")
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 11
                font.weight: Font.Bold
                font.letterSpacing: 1.2
            }
            Text {
                text: root.count === 0 ? (root.searched ? qsTr("Nenhuma fonte NDI encontrada")
                                                        : qsTr("Procurando fontes na rede…"))
                    : root.count === 1 ? qsTr("1 fonte encontrada")
                    : qsTr("%1 fontes encontradas").arg(root.count)
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
            }
        }
        Item { Layout.fillWidth: true }
        TButton {
            implicitHeight: 36
            text: qsTr("Procurar de novo")
            enabled: App.ndiSources.active
            onClicked: App.ndiSources.searchAgain()
        }
    }

    Rectangle {
        Layout.fillWidth: true
        visible: root.count > 0 || root.chosenAbsent
        implicitHeight: rows.implicitHeight
        radius: Theme.radiusControl
        color: Theme.card
        border.color: Theme.cardBorder
        clip: true

        ColumnLayout {
            id: rows
            width: parent.width
            spacing: 0

            RowLayout {
                Layout.fillWidth: true
                Layout.preferredHeight: 32
                Layout.leftMargin: 12
                Layout.rightMargin: 12
                spacing: 10

                Item { implicitWidth: 18 }
                Text {
                    Layout.fillWidth: true
                    text: qsTr("NOME")
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 11
                    font.weight: Font.Bold
                    font.letterSpacing: 0.8
                }
                Text {
                    Layout.preferredWidth: root.addressWidth
                    text: qsTr("IP")
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 11
                    font.weight: Font.Bold
                    font.letterSpacing: 0.8
                }
            }

            // A fonte do input que não está na rede agora: continua escolhida até o operador trocar.
            Rectangle {
                Layout.fillWidth: true
                visible: root.chosenAbsent
                implicitHeight: 48
                color: Theme.selected

                Rectangle { width: parent.width; height: 1; color: Theme.cardBorder }
                Rectangle { width: 3; height: parent.height; color: Theme.accent }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 10

                    NdiRadioMark { checked: true }
                    Text {
                        Layout.fillWidth: true
                        text: root.chosenMissing ? qsTr("%1 · fora da rede agora").arg(root.chosen) : root.chosen
                        color: root.chosenMissing ? Theme.warningText : Theme.text
                        font.family: Theme.sans
                        font.pixelSize: 12
                        elide: Text.ElideRight
                    }
                }
            }

            Repeater {
                model: root.sources
                delegate: NdiSourceRow {
                    id: sourceRow
                    Layout.fillWidth: true
                    chosenName: root.chosen
                    addressWidth: root.addressWidth
                    onClicked: root.form.setSetting("ndiName", sourceRow.name)
                }
            }
        }
    }

    Text {
        Layout.fillWidth: true
        text: qsTr("A câmera não aparece? Ela precisa estar na mesma rede e com o NDI ligado.")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }
}
