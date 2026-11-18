import QtQuick
import QtQuick.Layouts

// Linha da tabela de buses auxiliares (etapa 4: ainda desligada).
Rectangle {
    id: row

    required property string modelData

    implicitHeight: 48
    color: "transparent"

    Rectangle {
        anchors.top: parent.top
        width: parent.width
        height: 1
        color: Theme.cardBorder
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        spacing: 12

        Item {
            Layout.preferredWidth: 48
            Layout.preferredHeight: 28
            Rectangle {
                width: 28
                height: 28
                radius: 6
                color: Theme.panelBorder
                Text {
                    anchors.centerIn: parent
                    text: row.modelData
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 12
                    font.weight: Font.Bold
                }
            }
        }
        // Larguras iguais às do cabeçalho em AudioBusesCard (mockup: 48px 1fr 1.3fr 140px 64px).
        TTextField {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.horizontalStretchFactor: 10
            text: qsTr("Bus %1").arg(row.modelData)
            Accessible.name: qsTr("Nome do bus %1").arg(row.modelData)
        }
        TComboBox {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.horizontalStretchFactor: 13
            model: [{ id: "", name: qsTr("Nenhuma (uso interno)") }]
            currentIndex: 0
            Accessible.name: qsTr("Saída do bus %1").arg(row.modelData)
        }
        // Etapa 4: o uso de cada bus (transmissão, gravação, retorno) vem com o roteamento.
        Text {
            Layout.preferredWidth: 140
            text: qsTr("Sem uso no momento")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            elide: Text.ElideRight
        }
        Item {
            Layout.preferredWidth: 64
            Layout.fillHeight: true
            TSwitch {
                anchors.verticalCenter: parent.verticalCenter
                Accessible.name: qsTr("Ativar bus %1").arg(row.modelData)
            }
        }
    }
}
