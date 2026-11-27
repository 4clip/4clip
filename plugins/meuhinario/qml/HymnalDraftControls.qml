import QtQuick
import QtQuick.Layouts
import FourclipUi

// Sob a prévia do "Adicionar input › Hinário" (mockup AddHymnal): em que estrofe o primeiro hino
// começa, Reiniciar (volta à primeira) e as setas para trocá-la. Só mudam state.firstVerse do rascunho; nada vai ao ar. A
// posição fica numa linha acima das setas (o cabeçalho da prévia é do 4clip).
ColumnLayout {
    id: root

    required property InputDraftState form
    required property var controller
    readonly property var draft: controller.draft
    readonly property bool hasFirstHymn: (form.setting("state", {}).firstHymn || 0) > 0

    spacing: 8

    function chooseVerse(verse) {
        const copy = Object.assign({}, form.setting("state", {}))
        copy.firstVerse = verse
        form.setSetting("state", copy)
    }

    Text {
        Layout.fillWidth: true
        visible: text.length > 0
        text: root.draft.position
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        elide: Text.ElideRight
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 6

        // Sem primeiro hino a prévia mostra a apresentação real, que o rascunho não pode andar:
        // os botões ficam desabilitados (enabled: false pelo hasFirstHymn).
        TButton {
            implicitHeight: 36
            text: qsTr("Reiniciar")
            Accessible.name: qsTr("Voltar à primeira estrofe")
            enabled: root.hasFirstHymn && root.draft.firstVerse >= 0
            onClicked: root.chooseVerse(root.draft.firstVerse)
        }
        TButton {
            Layout.fillWidth: true
            implicitHeight: 36
            text: qsTr("Estrofe anterior")
            enabled: root.hasFirstHymn && root.draft.previousVerse >= 0
            onClicked: root.chooseVerse(root.draft.previousVerse)
        }
        TButton {
            Layout.fillWidth: true
            implicitHeight: 36
            text: qsTr("Próxima estrofe")
            enabled: root.hasFirstHymn && root.draft.nextVerse >= 0
            onClicked: root.chooseVerse(root.draft.nextVerse)
        }
    }
}
