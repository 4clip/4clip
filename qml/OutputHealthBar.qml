pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Saúde no rodapé, em duas linhas como os botões vizinhos (o rodapé é estreito). Com a transmissão
// no ar: tempo no ar e taxa de envio em cima, quadros perdidos embaixo, na cor do nível
// (bom / atenção / ruim). À direita, sempre, o relógio e o formato.
Item {
    id: root

    readonly property color levelColor: {
        switch (App.health.level) {
        case OutputHealth.Warning: return Theme.warning
        case OutputHealth.Bad: return Theme.program
        default: return Theme.success
        }
    }

    implicitWidth: row.implicitWidth
    implicitHeight: row.implicitHeight
    clip: true

    component Readout: Text {
        color: Theme.textSecondary
        font.family: Theme.mono
        font.pixelSize: 12
        elide: Text.ElideRight
    }

    RowLayout {
        id: row
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 4
        spacing: 12

        ColumnLayout {
            visible: App.health.live
            Layout.fillWidth: true
            Layout.minimumWidth: 60
            spacing: 2

            RowLayout {
                spacing: 6

                Rectangle {
                    implicitWidth: 8
                    implicitHeight: 8
                    radius: 4
                    color: root.levelColor
                    Accessible.role: Accessible.Indicator
                    Accessible.name: App.health.level === OutputHealth.Good ? qsTr("Saída boa")
                                     : App.health.level === OutputHealth.Warning ? qsTr("Saída pede atenção")
                                     : qsTr("Saída com problema")
                }

                Readout {
                    text: App.output.streamingTime
                    color: Theme.text
                    font.weight: Font.DemiBold
                }

                Readout {
                    Layout.fillWidth: true
                    text: App.health.bitrateText
                    color: App.health.level === OutputHealth.Good ? Theme.textSecondary : root.levelColor
                }
            }

            RowLayout {
                spacing: 6

                Readout {
                    Layout.fillWidth: true
                    color: App.health.level === OutputHealth.Good ? Theme.textTertiary : root.levelColor
                    text: App.health.droppedFrames > 0
                          ? qsTr("Quadros perdidos: %1 (%2%)").arg(App.health.droppedFrames)
                            .arg(App.health.droppedPercent.toLocaleString(Qt.locale(), "f", 1))
                          : qsTr("Quadros perdidos: %1").arg(0)
                }

                InfoTip {
                    text: qsTr("Quadros perdidos são imagens que não chegaram ao destino porque a rede ou o encoder não deram conta. Acima de 1% o indicador fica amarelo; acima de 5%, vermelho, e quem assiste já vê engasgos. Taxa em zero por alguns segundos também fica vermelha: o envio parou.")
                }
            }
        }

        Item {
            visible: !App.health.live
            Layout.fillWidth: true
        }

        ColumnLayout {
            spacing: 2

            Readout {
                Layout.alignment: Qt.AlignRight
                text: App.health.clock
                color: App.health.live ? Theme.text : Theme.textSecondary
                font.weight: Font.DemiBold
                Accessible.name: qsTr("Relógio: %1").arg(text)
            }

            Readout {
                Layout.alignment: Qt.AlignRight
                text: App.formatLabel
                color: Theme.textTertiary
                font.pixelSize: 11
            }
        }
    }
}
