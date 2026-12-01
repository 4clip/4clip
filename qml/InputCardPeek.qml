import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// O que um cartão minimizado esconde, ao passar o mouse nele: a miniatura, o nome, o detalhe e
// a engrenagem das opções. Fica dentro da área visível da grade (InputGrid.peekX e peekY): à direita
// do cartão, ou à esquerda quando não cabe, e nunca acima ou abaixo do que a grade mostra. Assim
// também não vai para baixo do vídeo nativo dos monitores, que ficam fora da grade.
Rectangle {
    id: peek

    // O cartão minimizado que ele descreve (InputCard); null escondido.
    property InputCard card: null
    readonly property bool hovered: hover.hovered

    signal propertiesRequested(int inputId)

    width: 220
    implicitHeight: content.implicitHeight + 2 * content.anchors.margins
    height: implicitHeight
    radius: Theme.radiusControl
    color: Theme.panel
    border.color: Theme.panelBorder
    visible: card !== null
    z: 10

    HoverHandler { id: hover }

    ColumnLayout {
        id: content
        anchors.fill: parent
        anchors.margins: 8
        spacing: 6

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: Math.round(width * 9 / 16)
            radius: 6
            color: Theme.video
            clip: true

            VideoView {
                anchors.fill: parent
                visible: !App.thumbnails.available
                inputId: peek.card ? peek.card.inputId : -1
                compact: true
            }
            ThumbnailView {
                anchors.fill: parent
                host: App.thumbnails
                target: VideoTarget.Input
                inputId: peek.card ? peek.card.inputId : -1
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 1
                Text {
                    Layout.fillWidth: true
                    text: peek.card ? qsTr("%1 · %2").arg(peek.card.number).arg(peek.card.name) : ""
                    color: Theme.text
                    font.family: Theme.sans
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }
                Text {
                    Layout.fillWidth: true
                    text: peek.card ? peek.card.detail : ""
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 11
                    elide: Text.ElideRight
                }
            }

            TButton {
                id: optionsButton
                implicitWidth: 36
                implicitHeight: 36
                leftPadding: 0
                rightPadding: 0
                Accessible.name: peek.card ? qsTr("Opções de %1").arg(peek.card.name) : ""
                ToolTip.visible: hovered
                ToolTip.delay: 600
                ToolTip.text: Accessible.name
                onClicked: if (peek.card) peek.propertiesRequested(peek.card.inputId)

                GearIcon {
                    anchors.centerIn: parent
                    size: 14
                    color: optionsButton.hovered ? Theme.text : Theme.textButton
                    hole: optionsButton.fill
                }
            }
        }

        Text {
            Layout.fillWidth: true
            text: qsTr("Botão direito no cartão restaura o tamanho.")
            color: Theme.textTertiary
            font.family: Theme.sans
            font.pixelSize: 11
            wrapMode: Text.WordWrap
        }
    }
}
