pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Cartão do passo do tour (design/mockup/OnboardingTour): progresso, título, texto, a ação
// esperada (o tour avança sozinho) ou "Entendi", e no fim os links e "Criar meu evento".
// Só lê App.tour e chama os Q_INVOKABLE dele.
Rectangle {
    id: card

    required property TourStepTexts texts
    readonly property var current: texts.step(App.tour.step)
    readonly property bool isAction: App.tour.kind === TourController.ActionStep
    readonly property bool isFinal: App.tour.kind === TourController.FinalStep

    // Foco no botão principal do passo. Passo de ação: no próprio cartão, sem botão nenhum,
    // para o Espaço (atalho do CUT) chegar ao switcher e não apertar "Sair do tour".
    function focusMain() {
        if (primary.visible)
            primary.forceActiveFocus(Qt.TabFocusReason)
        else
            card.forceActiveFocus(Qt.OtherFocusReason)
    }

    // Tab e Shift+Tab circulam só pelos botões do cartão: o resto da tela está sob o véu.
    function moveFocus(step) {
        const buttons = [leave]
        for (let i = 0; i < links.count; ++i)
            buttons.push(links.itemAt(i))
        buttons.push(back, doForMe, primary)
        const shown = buttons.filter(button => button && button.visible && button.enabled)
        if (shown.length === 0)
            return
        const at = shown.findIndex(button => button.activeFocus)
        const next = at < 0 ? (step > 0 ? 0 : shown.length - 1) : (at + step + shown.length) % shown.length
        shown[next].forceActiveFocus(Qt.TabFocusReason)
    }

    Keys.onTabPressed: event => {
        card.moveFocus(1)
        event.accepted = true
    }
    Keys.onBacktabPressed: event => {
        card.moveFocus(-1)
        event.accepted = true
    }

    width: 380
    implicitHeight: column.implicitHeight + 34
    radius: Theme.radiusWindow
    color: Theme.card
    border.color: Theme.fieldBorder
    Accessible.role: Accessible.Dialog
    Accessible.name: qsTr("Tour, passo %1: %2").arg(App.tour.step + 1).arg(current.title)

    // O cartão fica por cima do véu: nada atrás dele recebe o clique.
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        hoverEnabled: true
        onWheel: wheel => wheel.accepted = true
    }

    ColumnLayout {
        id: column
        x: 20
        y: 18
        width: parent.width - 40
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Text {
                Layout.fillWidth: true
                text: card.isFinal ? qsTr("FIM DO TOUR") : qsTr("PASSO %1 DE %2").arg(App.tour.step + 1).arg(App.tour.stepCount)
                color: Theme.accentText
                font.family: Theme.sans
                font.pixelSize: 11
                font.weight: Font.Bold
                font.letterSpacing: 1.2
            }
            CardButton {
                id: leave
                implicitHeight: 36
                leftPadding: 8
                rightPadding: 8
                textSize: 12
                text: qsTr("Sair do tour")
                fill: "transparent"
                stroke: "transparent"
                ink: Theme.textSecondary
                onClicked: App.tour.leave()
                onTabbed: step => card.moveFocus(step)
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.topMargin: 4
            implicitHeight: 4
            radius: 2
            color: Theme.cardBorder
            Rectangle {
                width: parent.width * (App.tour.step + 1) / App.tour.stepCount
                height: parent.height
                radius: 2
                color: Theme.accent
            }
        }

        Text {
            Layout.fillWidth: true
            Layout.topMargin: 14
            text: card.current.title
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 18
            font.weight: Font.DemiBold
            wrapMode: Text.WordWrap
        }

        Text {
            Layout.fillWidth: true
            Layout.topMargin: 8
            text: card.current.body
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 13
            lineHeight: 1.2
            wrapMode: Text.WordWrap
        }

        TourActionNote {
            Layout.fillWidth: true
            Layout.topMargin: 14
            visible: card.isAction
            action: card.current.action
            done: App.tour.actionDone
            canDoForMe: App.tour.canDoForMe
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.topMargin: 14
            visible: card.isFinal
            spacing: 8

            Repeater {
                id: links
                model: card.texts.links

                CardButton {
                    required property var modelData
                    Layout.fillWidth: true
                    implicitHeight: 40
                    alignLeft: true
                    textSize: 12
                    text: modelData.name
                    ink: Theme.textButton
                    // Sai do treino antes: a configuração vai para o preset do operador.
                    onClicked: App.tour.openLink(modelData.page)
                    onTabbed: step => card.moveFocus(step)

                    Text {
                        anchors.right: parent.right
                        anchors.rightMargin: 12
                        anchors.verticalCenter: parent.verticalCenter
                        text: "›"
                        color: Theme.textTertiary
                        font.pixelSize: 14
                        Accessible.ignored: true
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 16
            spacing: 8

            CardButton {
                id: back
                visible: App.tour.step > 0
                implicitHeight: 36
                textSize: 12
                text: qsTr("Voltar")
                ink: Theme.textButton
                onClicked: App.tour.back()
                onTabbed: step => card.moveFocus(step)
            }
            CardButton {
                id: doForMe
                // Ação por fazer: o 4clip a faz no preset de treino e o tour segue pelo caminho
                // normal; o operador nunca fica preso num passo.
                visible: App.tour.canDoForMe
                implicitHeight: 36
                textSize: 12
                text: qsTr("Fazer por mim")
                ink: Theme.textButton
                Accessible.description: qsTr("O 4clip faz esta ação no preset de treino e o tour continua.")
                onClicked: App.tour.doForMe()
                onTabbed: step => card.moveFocus(step)
            }
            Item { Layout.fillWidth: true }
            CardButton {
                id: primary
                // Ação por fazer: o tour avança sozinho, sem botão.
                visible: !card.isAction || App.tour.actionDone
                implicitHeight: 36
                textSize: 12
                text: card.isFinal ? qsTr("Criar meu evento") : card.isAction ? qsTr("Avançar") : qsTr("Entendi")
                fill: Theme.primary
                stroke: Theme.primary
                ink: Theme.textOnPrimary
                onClicked: card.isFinal ? App.tour.finish() : App.tour.next()
                onTabbed: step => card.moveFocus(step)
            }
        }
    }

    // Botão do cartão: o Tab dele circula pelo cartão em vez de seguir para a tela sob o véu
    // (o Keys roda antes da navegação por Tab do próprio botão).
    component CardButton: TButton {
        id: cardButton
        signal tabbed(int step)
        Keys.onTabPressed: event => {
            cardButton.tabbed(1)
            event.accepted = true
        }
        Keys.onBacktabPressed: event => {
            cardButton.tabbed(-1)
            event.accepted = true
        }
    }
}
