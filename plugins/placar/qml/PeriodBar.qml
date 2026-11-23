import QtQuick
import QtQuick.Layouts
import TakeUi

// O período do jogo (aba e janela Placar): rótulo atual com ‹ e ›; na aba também o "Ir para"
// com todos os períodos, prorrogação e pênaltis inclusos (só entram por aqui). O que cada botão
// pode fazer é do controlador: a tela só desliga ‹ no primeiro período e › no "Fim de jogo".
ColumnLayout {
    id: root

    required property var controller
    property bool showGoTo: true
    property string caption: ""
    property int buttonSize: 36
    property int labelSize: 15

    spacing: 10

    RowLayout {
        Layout.fillWidth: true
        spacing: 6

        TButton {
            implicitWidth: root.buttonSize
            implicitHeight: root.buttonSize
            leftPadding: 0
            rightPadding: 0
            enabled: root.controller.periodIndex > 0
            text: "‹"
            textSize: 18
            Accessible.name: qsTr("Período anterior")
            onClicked: root.controller.previousPeriod()
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            // fillWidth nos textos: sem ele a coluna não cresce e o rótulo fica colado no ‹.
            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                visible: root.caption.length > 0
                text: root.caption.toUpperCase()
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 11
                font.weight: Font.Bold
                font.letterSpacing: 1.2
            }
            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: root.controller.periodLabel
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: root.labelSize
                font.weight: Font.DemiBold
            }
        }
        TButton {
            implicitWidth: root.buttonSize
            implicitHeight: root.buttonSize
            leftPadding: 0
            rightPadding: 0
            enabled: root.controller.periodKind !== "end"
            text: "›"
            textSize: 18
            Accessible.name: qsTr("Próximo período")
            onClicked: root.controller.nextPeriod()
        }
    }

    FormField {
        Layout.fillWidth: true
        visible: root.showGoTo
        label: qsTr("Ir para")

        TComboBox {
            id: goTo
            Layout.fillWidth: true
            model: root.controller.periods
            textRole: "label"
            valueRole: "index"
            currentIndex: count > 0 ? indexOfValue(root.controller.periodIndex) : -1
            Accessible.name: qsTr("Ir para o período")
            onActivated: index => {
                if (!root.controller.goToPeriod(valueAt(index)))
                    goTo.currentIndex = Qt.binding(() => goTo.count > 0 ? goTo.indexOfValue(root.controller.periodIndex) : -1)
            }
        }
    }
}
