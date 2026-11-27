import QtQuick
import QtQuick.Layouts

// Rodapé do diálogo "Adicionar input": a dica (ou o problema do rascunho) à esquerda, Cancelar e a
// ação principal à direita. O diálogo decide o que cada botão faz.
RowLayout {
    id: footer

    required property InputDraftState form
    // A ação principal, para o tour apontar.
    readonly property alias addButton: addButton

    signal canceled()
    signal accepted()

    spacing: 10

    Text {
        Layout.fillWidth: true
        text: footer.form.problem.length > 0 ? footer.form.problem
            : footer.form.kind === InputKind.Browser ? qsTr("Overlays com fundo transparente funcionam melhor como Overlay 1–3, por cima da câmera.")
            : qsTr("Dê um nome que o voluntário reconheça na hora, como “Câmera Púlpito”.")
        color: footer.form.problem.length > 0 ? Theme.warning : Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        elide: Text.ElideRight
    }

    TButton {
        text: qsTr("Cancelar")
        onClicked: footer.canceled()
    }

    TButton {
        id: addButton
        text: qsTr("Adicionar input")
        fill: Theme.primary
        stroke: Theme.primary
        ink: Theme.textOnPrimary
        enabled: footer.form.kind >= 0 && footer.form.problem.length === 0
        onClicked: footer.accepted()
    }
}
