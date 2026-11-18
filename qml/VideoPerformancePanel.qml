pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Ao lado do formato (mockup SettingsGeneral): impacto no computador e teste de desempenho.
// O teste ainda não existe e sem ele não há base para estimar GPU, CPU e disco, então essas
// partes aparecem apagadas, sem números inventados; o que já se sabe do projeto aparece.
RowLayout {
    id: panel

    readonly property int destinations: App.streaming.enabledCount

    spacing: 16

    SettingsCard {
        Layout.fillWidth: true
        Layout.preferredWidth: 1
        Layout.alignment: Qt.AlignTop
        title: qsTr("Impacto no computador")

        // TODO(etapa 4): estimativa a partir do último teste de desempenho deste computador.
        ColumnLayout {
            Layout.fillWidth: true
            enabled: false
            opacity: 0.45
            spacing: 8

            RowLayout {
                Layout.fillWidth: true
                Text {
                    Layout.fillWidth: true
                    text: qsTr("Este projeto usa")
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 12
                }
                Text {
                    text: qsTr("— da GPU")
                    color: Theme.text
                    font.family: Theme.mono
                    font.pixelSize: 15
                    font.weight: Font.DemiBold
                }
            }
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 6
                radius: 3
                color: Theme.switchOff
                Accessible.role: Accessible.ProgressBar
                Accessible.name: qsTr("Uso estimado da GPU")
            }
            Fact { label: qsTr("CPU estimada"); value: qsTr("—") }
            Fact { label: qsTr("Disco por hora"); value: qsTr("—") }
        }

        Fact { label: qsTr("Inputs no projeto"); value: Number(App.inputs.count).toLocaleString(Qt.locale(), "f", 0) }
        Fact {
            label: qsTr("Transmissão")
            value: panel.destinations === 0 ? qsTr("Nenhum destino")
                 : panel.destinations === 1 ? qsTr("1 destino")
                 : qsTr("%1 destinos").arg(panel.destinations)
        }

        Text {
            Layout.fillWidth: true
            text: qsTr("A estimativa de GPU, CPU e disco chega com o teste de desempenho.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            wrapMode: Text.WordWrap
        }
    }

    // TODO(etapa 4): teste de desempenho (renderizar cenas de exemplo e medir a folga).
    SettingsCard {
        Layout.fillWidth: true
        Layout.preferredWidth: 1
        Layout.alignment: Qt.AlignTop
        title: qsTr("Teste de desempenho")
        description: qsTr("Renderiza cenas de exemplo por 30 segundos e diz quais formatos este computador aguenta com folga.")
        enabled: false
        opacity: 0.45

        TButton {
            Layout.fillWidth: true
            implicitHeight: 36
            opacity: 1 // o cartão já está apagado; o TButton desligado se apagaria de novo
            text: qsTr("Testar desempenho (30 s)")
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("Chega com o teste de desempenho. Faça fora do horário do evento: a imagem do program pode travar durante o teste.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            wrapMode: Text.WordWrap
        }
    }

    // Linha "rótulo ... valor" do cartão de impacto.
    component Fact: RowLayout {
        id: fact

        property string label
        property string value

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
