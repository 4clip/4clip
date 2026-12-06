pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Coluna central entre preview e program: Quick Play, CUT, transições e T-bar.
ColumnLayout {
    id: root

    // Configurações › Transições (engrenagem ou botão direito numa transição).
    signal settingsRequested

    // Faixa dos monitores baixa (notebook de 768 px): botões e T-bar mais baixos, para a coluna
    // não segurar a divisão com a grade nem encolher os monitores.
    property bool compact: false
    readonly property int buttonHeight: compact ? 32 : 40

    spacing: compact ? 5 : 8

    // Altura mínima: tudo no tamanho natural, com a T-bar no mínimo dela.
    readonly property real minimumHeight: implicitHeight - tbar.implicitHeight + tbar.Layout.minimumHeight

    TButton {
        Layout.fillWidth: true
        implicitHeight: root.buttonHeight
        text: qsTr("Quick Play")
        fill: Theme.quickPlayFill
        stroke: Theme.quickPlayBorder
        ink: Theme.success
        enabled: !App.switcher.busy
        shortcutAction: "quickPlay"
        onClicked: App.switcher.quickPlay()
    }

    TButton {
        Layout.fillWidth: true
        implicitHeight: root.buttonHeight
        text: qsTr("CUT")
        font.letterSpacing: 1
        enabled: !App.switcher.busy
        shortcutAction: "cut"
        onClicked: App.switcher.cut()
    }

    GridLayout {
        Layout.fillWidth: true
        columns: 2
        rowSpacing: root.compact ? 4 : 6
        columnSpacing: 6

        Repeater {
            model: App.transitions.buttons

            delegate: TransitionTile {
                required property var modelData

                Layout.fillWidth: true
                implicitHeight: root.compact ? 34 : 40
                button: modelData
                chosen: App.switcher.lastTransition === modelData.name
                enabled: !App.switcher.busy
                onClicked: App.switcher.runTransition(modelData.name)

                // Botão direito: abre a configuração das transições.
                TapHandler {
                    acceptedButtons: Qt.RightButton
                    onTapped: root.settingsRequested()
                }
            }
        }
    }

    TBarControl {
        id: tbar
        Layout.alignment: Qt.AlignHCenter
        Layout.fillHeight: true
        Layout.minimumHeight: root.compact ? 50 : 70
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 4

        Text {
            Layout.fillWidth: true
            text: qsTr("Última: %1").arg(App.switcher.lastTransition)
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            elide: Text.ElideRight
        }

        TButton {
            id: gearButton
            implicitWidth: root.compact ? 28 : 36
            implicitHeight: root.compact ? 28 : 36
            leftPadding: 0
            rightPadding: 0
            ToolTip.visible: hovered
            ToolTip.delay: 600
            ToolTip.text: qsTr("Configurar transições")
            Accessible.name: qsTr("Configurar transições")
            onClicked: root.settingsRequested()

            GearIcon {
                anchors.centerIn: parent
                color: gearButton.hovered ? Theme.text : Theme.textSecondary
                hole: gearButton.fill
            }
        }
    }
}
