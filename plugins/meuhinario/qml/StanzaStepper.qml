import QtQuick
import QtQuick.Layouts
import FourclipUi

// ⏮ reiniciar · ‹ tela anterior · posição · próxima tela ›, como as setas de um input Slides, para
// a aba do input e a barra "No ar" da janela Hinário. Só chama as ações do plugin
// (meuhinario.first, .previous e .next, as mesmas do cartão, de Home ← → e da API) e mostra a
// posição; quem decide se o botão age é o PresentationHub (`view.canFirst`, `view.canPrevious`,
// `view.canNext` de inputView).
RowLayout {
    id: root

    required property int inputId
    required property var view // PresentationHub::inputView(inputId)
    readonly property var slides: view.slides || []
    readonly property var currentSlide: slides[view.index] || ({})

    spacing: 8

    function run(action) {
        App.plugins.run(action, root.inputId)
    }

    TButton {
        implicitHeight: 36
        enabled: root.view.canFirst === true
        text: qsTr("⏮︎ Reiniciar")
        Accessible.name: qsTr("Reiniciar (primeira tela)")
        onClicked: root.run("meuhinario.first")
    }
    TButton {
        implicitHeight: 36
        enabled: root.view.canPrevious === true
        text: qsTr("‹ Anterior")
        Accessible.name: qsTr("Tela anterior")
        onClicked: root.run("meuhinario.previous")
    }
    Text {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignHCenter
        text: !root.view.hymn || !root.view.hymn.id ? qsTr("Nenhum hino")
              : !root.view.visible ? qsTr("Parado · a seta mostra a letra de novo")
              : qsTr("Tela %1 de %2 · %3").arg(root.view.index + 1).arg(root.view.count).arg(root.currentSlide.label || "")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        elide: Text.ElideRight
    }
    TButton {
        implicitHeight: 36
        enabled: root.view.canNext === true
        text: qsTr("Próxima ›")
        Accessible.name: qsTr("Próxima tela")
        onClicked: root.run("meuhinario.next")
    }
}
