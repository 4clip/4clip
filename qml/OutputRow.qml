import QtQuick
import QtQuick.Layouts

// Uma linha da tabela de saídas externas (delegate de App.externalOutputs.outputs).
Rectangle {
    id: row

    required property int index
    required property int number
    required property string sourceKey
    required property string sourceKind
    required property string destinationKey
    required property string destinationKind
    required property bool active
    required property string status
    required property string screenName
    required property int screenWidth
    required property int screenHeight
    required property int refreshRate
    required property int conflictWith
    required property string networkName
    required property string reasonKey

    property var sourceChoices: []
    property var destinationChoices: []

    implicitHeight: 56
    color: "transparent"
    opacity: active ? 1 : 0.7

    Rectangle { anchors.top: parent.top; width: parent.width; height: 1; color: Theme.cardBorder }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        spacing: 12

        RowLayout {
            Layout.fillWidth: false
            Layout.preferredWidth: 96
            spacing: 8
            Rectangle {
                Layout.preferredWidth: 26
                Layout.preferredHeight: 26
                radius: 6
                color: row.active ? Theme.chipActive : Theme.panelBorder
                Text {
                    anchors.centerIn: parent
                    text: row.number
                    color: row.active ? Theme.chipActiveText : Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 13
                    font.weight: Font.Bold
                }
            }
            Text {
                text: qsTr("Saída %1").arg(row.number)
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }
        }

        TComboBox {
            Layout.fillWidth: true
            Layout.preferredWidth: 100
            model: row.sourceChoices
            currentIndex: count > 0 ? indexOfValue(row.sourceKey) : -1
            Accessible.name: qsTr("Fonte da saída %1").arg(row.number)
            onActivated: App.externalOutputs.setSource(row.index, currentValue)
        }

        TComboBox {
            id: destination
            Layout.fillWidth: true
            Layout.preferredWidth: 130
            model: row.destinationChoices
            enabledRole: "available"
            currentIndex: destination.appliedIndex()
            Accessible.name: qsTr("Destino da saída %1").arg(row.number)
            // O controlador pode recusar (destino indisponível): a lista volta ao que vale.
            onActivated: index => {
                App.externalOutputs.setDestination(row.index, destination.valueAt(index))
                destination.currentIndex = Qt.binding(destination.appliedIndex)
            }

            function appliedIndex() {
                return destination.count > 0 ? destination.indexOfValue(row.destinationKey) : -1
            }
        }

        OutputStatus {
            Layout.fillWidth: true
            Layout.preferredWidth: 100
            status: row.status
            sourceKind: row.sourceKind
            destinationKind: row.destinationKind
            screenName: row.screenName
            screenWidth: row.screenWidth
            screenHeight: row.screenHeight
            refreshRate: row.refreshRate
            conflictWith: row.conflictWith
            networkName: row.networkName
            reasonKey: row.reasonKey
        }

        Item {
            Layout.preferredWidth: 64
            Layout.fillHeight: true
            TSwitch {
                anchors.verticalCenter: parent.verticalCenter
                checked: row.active
                Accessible.name: qsTr("Ativar saída %1").arg(row.number)
                onToggled: App.externalOutputs.setActive(row.index, checked)
            }
        }
    }
}
