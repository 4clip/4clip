import QtQuick
import QtQuick.Layouts

// Aba do painel de propriedades. Posição: zoom, pan, rotação e recorte.
// Edita o rascunho `form` (InputDraftState); o painel aplica ao vivo.
ColumnLayout {
    id: root

    property InputDraftState form

    spacing: 20

    // TODO(aba): conteúdo conforme design/mockup/Properties.dc.html.
    Text {
        Layout.fillWidth: true
        text: qsTr("Em construção.")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
    }
}
