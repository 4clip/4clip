pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Cartão TESTE DE DESEMPENHO (mockup SettingsGeneral): testa 720p30, 1080p30, 1080p60 e 4K30
// neste computador (App.performanceTest) e mostra o veredito de cada um com a data do teste.
// Só testa com nada no ar; o motivo da recusa aparece embaixo do botão.
SettingsCard {
    id: card

    readonly property var test: App.performanceTest
    readonly property bool canStart: test.blocker.length === 0
    readonly property var dots: ({ plenty: Theme.levelGood, comfortable: Theme.levelGood,
                                   tight: Theme.warning, notRecommended: Theme.levelBad })
    readonly property var inks: ({ plenty: Theme.success, comfortable: Theme.success,
                                   tight: Theme.warningText, notRecommended: Theme.dangerText })
    readonly property var verdicts: ({
        plenty: qsTr("Com muita folga"),
        comfortable: qsTr("Com folga"),
        tight: qsTr("Aguenta, sem sobra"),
        notRecommended: qsTr("Não recomendado")
    })
    readonly property var blockers: ({
        onAir: qsTr("Pare a gravação, a transmissão, o MultiCorder, o telão e as saídas externas para testar."),
        replay: qsTr("Desligue o replay (Configurações › Gravação) para testar.")
    })

    title: qsTr("Teste de desempenho")
    description: qsTr("Renderiza cenas de exemplo por 30 segundos e diz quais formatos este computador aguenta com folga.")

    ColumnLayout {
        Layout.fillWidth: true
        visible: card.test.hasResults && !card.test.running
        spacing: 6

        Repeater {
            model: card.test.results
            delegate: ColumnLayout {
                id: row
                required property string label
                required property string headroom
                required property bool estimated
                required property bool encoded

                Layout.fillWidth: true
                spacing: 1
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Rectangle {
                        implicitWidth: 8
                        implicitHeight: 8
                        radius: 4
                        color: card.dots[row.headroom] ?? Theme.neutralDot
                    }
                    Text {
                        Layout.preferredWidth: 64
                        text: row.label
                        color: Theme.text
                        font.family: Theme.mono
                        font.pixelSize: 12
                    }
                    Text {
                        Layout.fillWidth: true
                        text: card.verdicts[row.headroom] ?? ""
                        color: card.inks[row.headroom] ?? Theme.text
                        font.family: Theme.sans
                        font.pixelSize: 12
                        elide: Text.ElideRight
                    }
                }
                // O que a medida não cobriu (FormatMeasurement): taxa acima da do program ou
                // sem o encoder ligado.
                Text {
                    Layout.fillWidth: true
                    Layout.leftMargin: 80
                    visible: row.estimated || !row.encoded
                    text: row.estimated && !row.encoded ? qsTr("Estimado pela taxa do program e sem medir a codificação.")
                        : row.estimated ? qsTr("Estimado: o teste roda na taxa do program.")
                        : qsTr("Sem medir a codificação: o encoder da gravação não ligou.")
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 11
                    wrapMode: Text.WordWrap
                }
            }
        }
        Text {
            text: qsTr("Último teste: %1 às %2")
                .arg(card.test.testedAt.toLocaleDateString(Qt.locale(), Locale.ShortFormat))
                .arg(card.test.testedAt.toLocaleTimeString(Qt.locale(), "HH:mm"))
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
        }
    }

    ColumnLayout {
        Layout.fillWidth: true
        visible: card.test.running
        spacing: 6

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 6
            radius: 3
            color: Theme.field
            Accessible.role: Accessible.ProgressBar
            Accessible.name: qsTr("Andamento do teste de desempenho")

            Rectangle {
                width: parent.width * card.test.progress
                height: parent.height
                radius: 3
                color: Theme.accent
            }
        }
        Text {
            Layout.fillWidth: true
            text: card.test.secondsLeft === 1 ? qsTr("Testando %1… 1 s restante").arg(card.test.currentFormat)
                : qsTr("Testando %1… %2 s restantes").arg(card.test.currentFormat).arg(card.test.secondsLeft)
            color: Theme.textButton
            font.family: Theme.sans
            font.pixelSize: 12
        }
    }

    TButton {
        Layout.fillWidth: true
        implicitHeight: 36
        enabled: card.test.running || card.canStart
        text: card.test.running ? qsTr("Cancelar teste") : qsTr("Testar desempenho (30 s)")
        onClicked: card.test.running ? card.test.cancel() : card.test.start()
    }

    Text {
        Layout.fillWidth: true
        visible: !card.test.running && !card.canStart
        text: card.blockers[card.test.blocker] ?? ""
        color: Theme.warningText
        font.family: Theme.sans
        font.pixelSize: 11
        wrapMode: Text.WordWrap
    }

    Text {
        Layout.fillWidth: true
        text: qsTr("Faça fora do horário do evento: a imagem do program pode travar durante o teste.")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 11
        wrapMode: Text.WordWrap
    }
}
