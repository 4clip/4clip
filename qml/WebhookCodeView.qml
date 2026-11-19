import QtQuick
import QtQuick.Controls.Basic

// Bloco de código só de leitura (JSON, cabeçalhos HTTP) das telas de Webhooks: fonte mono, fundo
// de campo, quebra de linha e rolagem quando passa da altura. O texto pode ser selecionado.
Rectangle {
    id: block

    property string text
    property color ink: Theme.textButton
    property int textSize: 12
    property int wrapMode: TextEdit.Wrap
    // Altura máxima quando o bloco segue o conteúdo (sem Layout.fillHeight).
    property int maximumHeight: 100000

    implicitHeight: Math.min(maximumHeight, code.implicitHeight + 2)
    radius: Theme.radiusControl
    color: Theme.field
    border.color: Theme.fieldBorder

    ScrollView {
        anchors.fill: parent
        anchors.margins: 1
        clip: true
        contentWidth: availableWidth
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

        TextArea {
            id: code
            readOnly: true
            selectByMouse: true
            padding: 12
            text: block.text
            color: block.ink
            selectionColor: Theme.accent
            selectedTextColor: Theme.textOnPrimary
            font.family: Theme.mono
            font.pixelSize: block.textSize
            wrapMode: block.wrapMode
            background: null
            Accessible.name: block.Accessible.name
        }
    }
}
