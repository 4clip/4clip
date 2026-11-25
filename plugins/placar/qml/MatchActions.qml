import QtQuick
import QtQuick.Layouts
import FourclipUi

// "Desfazer" e "Zerar jogo…" (aba e janela Placar). Zerar pede confirmação aqui; pelo atalho não
// pede, e o Desfazer (20 passos) volta tudo.
RowLayout {
    id: root

    required property var controller
    property bool fillButtons: true
    property int buttonHeight: 36

    spacing: 8

    TButton {
        Layout.fillWidth: root.fillButtons
        Layout.preferredWidth: root.fillButtons ? 1 : -1
        implicitHeight: root.buttonHeight
        enabled: root.controller.canUndo
        text: qsTr("Desfazer")
        onClicked: root.controller.undo()
    }
    TButton {
        Layout.fillWidth: root.fillButtons
        Layout.preferredWidth: root.fillButtons ? 1 : -1
        implicitHeight: root.buttonHeight
        enabled: root.controller.hasMatch
        text: qsTr("Zerar jogo…")
        fill: Theme.dangerBg
        stroke: Theme.dangerBorder
        ink: Theme.dangerText
        onClicked: resetConfirm.open()
    }

    ConfirmDialog {
        id: resetConfirm
        title: qsTr("Zerar o jogo?")
        message: qsTr("Os pontos voltam a 0 × 0 e o relógio ao começo. Os times continuam.")
        confirmText: qsTr("Zerar")
        onConfirmed: root.controller.reset()
    }
}
