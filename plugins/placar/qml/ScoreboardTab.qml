import QtQuick
import QtQuick.Layouts
import FourclipUi

// Aba "Placar" do painel de propriedades (mockup ScoreboardTab): aviso de retomada, pontos,
// relógio, período (com "Ir para", Desfazer e Zerar), times, esporte e tempo, o visual deste
// input e o botão da janela Placar. Todos os inputs Placar do preset mostram o mesmo jogo: só o
// visual é deste input. Mudar esporte ou tempo com o jogo começado pede confirmação (zera o jogo);
// escolher de novo o que já está não muda nada.
ColumnLayout {
    id: root

    required property InputDraftState form
    required property int inputId
    required property var controller
    readonly property var look: controller.looks[String(inputId)] || ({})
    property var pendingSetup: null

    spacing: 18
    enabled: controller.hasMatch

    function chooseSetup(chosen) {
        if (!root.controller.changesSetup(chosen)) {
            sportFields.revert() // o mesmo de antes: nada a zerar
            return
        }
        if (!root.controller.matchStarted()) {
            root.controller.setSetup(chosen)
            return
        }
        root.pendingSetup = chosen
        setupConfirm.open()
    }

    ResumeBanner {
        Layout.fillWidth: true
        controller: root.controller
    }

    FormSection {
        Layout.fillWidth: true
        title: qsTr("Jogo")

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            TeamScorePad {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                controller: root.controller
                side: "home"
                sideLabel: qsTr("Casa")
                team: root.controller.home
            }
            TeamScorePad {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                controller: root.controller
                side: "away"
                sideLabel: qsTr("Visitante")
                team: root.controller.away
            }
        }
    }

    FormSection {
        Layout.fillWidth: true
        visible: root.controller.hasClock
        title: qsTr("Relógio")

        ClockPanel {
            Layout.fillWidth: true
            controller: root.controller
        }
    }

    FormSection {
        Layout.fillWidth: true
        title: qsTr("Período")

        PeriodBar {
            Layout.fillWidth: true
            controller: root.controller
        }
        MatchActions {
            Layout.fillWidth: true
            controller: root.controller
        }
    }

    FormSection {
        Layout.fillWidth: true
        title: qsTr("Times")

        TeamRow {
            Layout.fillWidth: true
            controller: root.controller
            side: "home"
            title: qsTr("Casa")
            team: root.controller.home
        }
        TeamRow {
            Layout.fillWidth: true
            controller: root.controller
            side: "away"
            title: qsTr("Visitante")
            team: root.controller.away
        }
    }

    FormSection {
        Layout.fillWidth: true
        title: qsTr("Esporte e tempo")

        SportCompactFields {
            id: sportFields
            Layout.fillWidth: true
            controller: root.controller
            setup: root.controller.setup
            onEdited: chosen => root.chooseSetup(chosen)
        }
    }

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 8

        LookFields {
            Layout.fillWidth: true
            layout: root.look.layout || "bar"
            corner: root.look.corner || "topLeft"
            onEdited: (chosenLayout, chosenCorner) => root.controller.setInputLook(root.inputId, chosenLayout, chosenCorner)
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("Só este input muda. Os outros inputs Placar continuam com o visual deles e o mesmo jogo.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
    }

    TButton {
        Layout.fillWidth: true
        implicitHeight: 40
        text: qsTr("Abrir janela Placar")
        onClicked: root.controller.windowOpen = true
    }

    ConfirmDialog {
        id: setupConfirm
        title: qsTr("Mudar o esporte ou o tempo zera o jogo. Continuar?")
        message: qsTr("Os pontos voltam a 0 × 0 e o relógio ao começo. Os times continuam.")
        confirmText: qsTr("Continuar")
        onConfirmed: {
            if (root.pendingSetup)
                root.controller.setSetup(root.pendingSetup)
            root.pendingSetup = null
        }
        onClosed: sportFields.revert() // cancelado: as listas voltam ao jogo atual
    }
}
