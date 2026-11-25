pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Rodapé das boas-vindas: pontos dos slides (clicáveis), "Mostrar ao abrir o 4clip" e os botões
// Voltar / Avançar, ou no último slide "Explorar sozinho" e "Começar o tour".
Item {
    id: footer

    required property int slide
    required property var titles // título de cada slide, para os pontos
    readonly property bool last: slide === titles.length - 1

    signal goTo(int index)
    signal exploreRequested
    signal tourRequested

    implicitHeight: 72

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 20
        anchors.rightMargin: 20
        spacing: 12

        Row {
            Accessible.role: Accessible.Grouping
            Accessible.name: qsTr("Slides")

            Repeater {
                model: footer.titles

                // Ponto de 8 px num alvo de 36 px de altura.
                AbstractButton {
                    id: dot
                    required property int index
                    required property string modelData
                    readonly property bool current: index === footer.slide

                    implicitWidth: (current ? 24 : 8) + 8
                    implicitHeight: 36
                    focusPolicy: Qt.TabFocus
                    hoverEnabled: true
                    Accessible.name: qsTr("Ir para o slide %1: %2").arg(index + 1).arg(modelData)
                    onClicked: footer.goTo(index)

                    background: Item {
                        Rectangle {
                            anchors.centerIn: parent
                            width: dot.current ? 24 : 8
                            height: 8
                            radius: 4
                            color: dot.current ? Theme.accent : dot.hovered ? Theme.neutralDot : Theme.switchOff
                            border.width: dot.visualFocus ? 2 : 0
                            border.color: Theme.accentText
                        }
                    }
                    contentItem: Item {}
                }
            }
        }

        Item { Layout.fillWidth: true }

        TCheckBox {
            id: showBox
            boxSize: 16
            on: App.onboarding.showOnStartup
            Accessible.name: showLabel.text
            onChangeRequested: on => App.onboarding.showOnStartup = on
        }
        Text {
            id: showLabel
            Layout.rightMargin: 8
            text: qsTr("Mostrar ao abrir o 4clip")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            TapHandler { onTapped: showBox.changeRequested(!showBox.on) }
        }

        TButton {
            visible: footer.slide > 0
            implicitHeight: 40
            text: qsTr("Voltar")
            ink: Theme.textButton
            onClicked: footer.goTo(footer.slide - 1)
        }
        TButton {
            visible: footer.last
            implicitHeight: 40
            text: qsTr("Explorar sozinho")
            ink: Theme.textButton
            onClicked: footer.exploreRequested()
        }
        TButton {
            id: primary
            implicitHeight: 40
            leftPadding: 20
            rightPadding: 20
            text: footer.last ? qsTr("Começar o tour") : qsTr("Avançar")
            fill: Theme.primary
            stroke: Theme.primary
            ink: Theme.textOnPrimary
            onClicked: footer.last ? footer.tourRequested() : footer.goTo(footer.slide + 1)
        }
    }

    function focusMain() {
        primary.forceActiveFocus(Qt.TabFocusReason)
    }
}
