pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import FourclipUi

// Faixa "No ar" no pé da janela Hinário: o hino da apresentação principal andando como um input
// Slides, sem sair da janela. ‹ › e apresentar/parar chamam as ações do plugin no input principal
// (PresentationHub::mainInputId); as telas do hino ficam numa fila horizontal, com a atual marcada,
// e o clique pula para ela (PresentationHub::jump).
Rectangle {
    id: bar

    required property var hub
    readonly property int inputId: hub.mainInputId
    // Ler `revision` refaz a vista a cada mudança da apresentação.
    readonly property var view: hub.revision >= 0 && inputId >= 0 ? hub.inputView(inputId) : ({})
    readonly property var hymn: view.hymn || ({})

    implicitHeight: column.implicitHeight + 24
    color: Theme.card
    border.color: Theme.panelBorder

    ColumnLayout {
        id: column
        anchors.fill: parent
        anchors.margins: 12
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            ColumnLayout {
                Layout.preferredWidth: 260
                spacing: 2
                Text {
                    text: qsTr("NO AR NOS INPUTS HINÁRIO")
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 11
                    font.weight: Font.Bold
                    font.letterSpacing: 1.2
                }
                Text {
                    Layout.fillWidth: true
                    text: bar.hymn.id ? qsTr("%1 · %2").arg(bar.hymn.number).arg(bar.hymn.name)
                                      : qsTr("Nenhum hino. Escolha um e clique em “Apresentar agora”.")
                    color: Theme.text
                    font.family: Theme.sans
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }
            }
            StanzaStepper {
                Layout.fillWidth: true
                inputId: bar.inputId
                view: bar.view
            }
            TButton {
                implicitHeight: 36
                enabled: !!bar.hymn.id
                text: bar.view.visible ? qsTr("■ Parar") : qsTr("▶︎ Apresentar")
                ink: bar.view.visible ? Theme.dangerText : Theme.success
                onClicked: App.plugins.run("meuhinario.toggle", bar.inputId)
            }
        }

        ListView {
            id: screens
            Layout.fillWidth: true
            Layout.preferredHeight: 52
            visible: !!bar.hymn.id
            orientation: ListView.Horizontal
            clip: true
            spacing: 6
            model: bar.view.slides || []
            currentIndex: bar.view.index !== undefined ? bar.view.index : -1
            onCurrentIndexChanged: positionViewAtIndex(currentIndex, ListView.Contain)
            ScrollBar.horizontal: ScrollBar {}

            delegate: TButton {
                required property var modelData
                required property int index
                width: 168
                height: 48
                alignLeft: true
                text: qsTr("%1  %2").arg(index + 1).arg(modelData.label)
                subtitle: modelData.preview
                ink: modelData.chorus ? Theme.warning : Theme.text
                fill: modelData.current ? Theme.selected : Theme.button
                stroke: modelData.current ? Theme.accent : Theme.fieldBorder
                onClicked: bar.hub.jump(bar.inputId, modelData.verse, modelData.offset)
            }
        }
    }
}
