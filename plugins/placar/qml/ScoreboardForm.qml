import QtQuick
import QtQuick.Layouts
import TakeUi

// "Adicionar input › Placar" (mockup AddScoreboard): esporte, times, tempo de jogo e o visual
// deste input. Grava em settings.state: `setup` {sport, periodMinutes, direction, bestOf,
// periods}, `home`/`away` {name, short, color} e `layout`/`corner`. O plugin cria o jogo com isso
// só se o preset ainda não tem um; com jogo, o formulário mostra os times dele (só leitura) e
// só o visual: todos os inputs Placar do preset mostram o mesmo jogo.
ColumnLayout {
    id: root

    required property InputDraftState form
    required property int inputId
    required property var controller
    readonly property var values: form.setting("state", {})
    // Reler `home` refaz a consulta quando o jogo do preset muda (ou aparece).
    readonly property var info: root.controller.home !== null ? root.controller.draftInfo() : ({})
    readonly property bool hasMatch: info.hasMatch === true
    readonly property var setup: values.setup || root.controller.sportDefaults("football")

    spacing: 20

    function setState(key, value) {
        const copy = Object.assign({}, root.form.setting("state", {}))
        if (JSON.stringify(copy[key]) === JSON.stringify(value))
            return
        copy[key] = value
        root.form.setSetting("state", copy)
    }

    function teamOf(key) {
        return root.values[key] || root.info[key] || ({})
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: notice.implicitHeight + 24
        radius: Theme.radiusCard
        color: Theme.selected
        border.color: Theme.accent
        Accessible.role: Accessible.StaticText
        Accessible.name: noticeTitle.text

        ColumnLayout {
            id: notice
            anchors.fill: parent
            anchors.margins: 12
            spacing: 2

            Text {
                id: noticeTitle
                Layout.fillWidth: true
                text: root.hasMatch
                      ? qsTr("Este input vai mostrar o mesmo jogo: %1 × %2").arg(root.info.home.short).arg(root.info.away.short)
                      : qsTr("Primeiro placar deste preset")
                color: Theme.accentTextStrong
                font.family: Theme.sans
                font.pixelSize: 13
                font.weight: Font.DemiBold
                wrapMode: Text.WordWrap
            }
            Text {
                Layout.fillWidth: true
                text: root.hasMatch
                      ? qsTr("Todos os inputs Placar do preset mostram o mesmo jogo.")
                      : qsTr("Todos os inputs Placar do preset mostram o mesmo jogo. Para o intervalo, adicione outro com o visual Tela cheia.")
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
        }
    }

    SportFields {
        Layout.fillWidth: true
        visible: !root.hasMatch
        controller: root.controller
        setup: root.setup
        onEdited: chosen => root.setState("setup", chosen)
    }

    FormSection {
        Layout.fillWidth: true
        visible: !root.hasMatch
        title: qsTr("Times")

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            TeamFields {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                controller: root.controller
                team: root.teamOf("home")
                title: qsTr("Casa")
                where: qsTr("Fica à esquerda")
                onEdited: updated => root.setState("home", updated)
            }
            TeamFields {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                controller: root.controller
                team: root.teamOf("away")
                title: qsTr("Visitante")
                where: qsTr("Fica à direita")
                onEdited: updated => root.setState("away", updated)
            }
        }

        Text {
            Layout.fillWidth: true
            text: qsTr("A sigla tem até 4 letras e aparece na barra. Dá para mudar tudo depois, no painel do input, até no meio do jogo.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
    }

    LookFields {
        Layout.fillWidth: true
        layout: root.values.layout || "bar"
        corner: root.values.corner || "topLeft"
        onEdited: (chosenLayout, chosenCorner) => {
            root.setState("layout", chosenLayout)
            root.setState("corner", chosenCorner)
        }
    }
}
