pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Cartão IMPACTO NO COMPUTADOR (mockup SettingsGeneral): GPU e CPU estimadas para o formato do
// projeto a partir do último teste de desempenho deste computador (App.computerImpact faz a
// conta) e o que o projeto tem. Sem teste, GPU e CPU ficam "—" e o texto convida a testar.
SettingsCard {
    id: card

    readonly property var impact: App.computerImpact
    readonly property bool estimated: impact.hasEstimate
    readonly property var levelColors: ({ comfortable: Theme.levelGood, moderate: Theme.warning, limit: Theme.levelBad })
    readonly property var levelTexts: ({ comfortable: Theme.success, moderate: Theme.warningText, limit: Theme.dangerText })
    readonly property var verdicts: ({
        comfortable: qsTr("Folga confortável para o evento inteiro."),
        moderate: qsTr("Ok, mas evite adicionar muitos efeitos."),
        limit: qsTr("No limite: risco de quadros perdidos ao vivo.")
    })

    function count(value) {
        return Number(value).toLocaleString(Qt.locale(), "f", 0)
    }

    title: qsTr("Impacto no computador")

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 2

        Text {
            text: qsTr("Este projeto usa")
            color: Theme.textButton
            font.family: Theme.sans
            font.pixelSize: 13
        }
        RowLayout {
            spacing: 6
            Text {
                Layout.alignment: Qt.AlignBaseline
                text: card.estimated ? qsTr("~%1%").arg(card.impact.gpuPercent) : qsTr("—")
                color: Theme.text
                font.family: Theme.mono
                font.pixelSize: 30
                font.weight: Font.DemiBold
            }
            Text {
                Layout.alignment: Qt.AlignBaseline
                text: qsTr("da GPU")
                color: Theme.textButton
                font.family: Theme.sans
                font.pixelSize: 13
            }
        }
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: 10
        radius: 5
        color: Theme.field
        border.color: Theme.cardBorder
        Accessible.role: Accessible.ProgressBar
        Accessible.name: qsTr("Uso estimado da GPU")

        Rectangle {
            visible: card.estimated
            x: 1
            y: 1
            height: parent.height - 2
            width: (parent.width - 2) * Math.min(card.impact.gpuPercent, 100) / 100
            radius: 4
            color: card.levelColors[card.impact.level] ?? Theme.levelGood
        }
    }

    Text {
        Layout.fillWidth: true
        text: card.estimated ? card.verdicts[card.impact.level] ?? ""
                             : qsTr("Faça o teste de desempenho para estimar a GPU e a CPU deste computador.")
        color: card.estimated ? card.levelTexts[card.impact.level] ?? Theme.text : Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        font.weight: card.estimated ? Font.DemiBold : Font.Normal
        wrapMode: Text.WordWrap
    }

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 6

        Fact { label: qsTr("CPU extra estimada"); value: card.estimated ? qsTr("~%1%").arg(card.impact.cpuPercent) : qsTr("—") }
        Fact { label: qsTr("Inputs no projeto"); value: card.count(card.impact.inputCount) }
        Fact { label: qsTr("Câmeras no projeto"); value: card.count(card.impact.cameraCount) }
        Fact {
            label: qsTr("Transmissão")
            value: card.impact.destinationCount === 0 ? qsTr("Nenhum destino")
                 : card.impact.destinationCount === 1 ? qsTr("1 destino")
                 : qsTr("%1 destinos").arg(card.count(card.impact.destinationCount))
        }
        Fact { label: qsTr("Gravação + ISO"); value: qsTr("1 + %1").arg(card.count(card.impact.isoCount)) }
        Fact {
            label: qsTr("Disco por hora")
            value: qsTr("~%1 GB").arg(Number(card.impact.diskGigabytesPerHour).toLocaleString(Qt.locale(), "f", 0))
        }
    }

    Text {
        Layout.fillWidth: true
        text: qsTr("Estimativa baseada no último teste de desempenho deste computador. Muda conforme o formato escolhido.")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 11
        wrapMode: Text.WordWrap
    }

    // Linha "rótulo … valor".
    component Fact: RowLayout {
        id: fact

        required property string label
        required property string value

        Layout.fillWidth: true
        spacing: 10

        Text {
            Layout.fillWidth: true
            text: fact.label
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
        }
        Text {
            text: fact.value
            color: Theme.text
            font.family: Theme.mono
            font.pixelSize: 12
        }
    }
}
