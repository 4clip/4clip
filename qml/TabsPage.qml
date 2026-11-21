pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Configurações › Abas de inputs (design/mockup/TabsManage): lista de abas à esquerda,
// edição da aba escolhida à direita. "Todos" é fixa e sempre mostra todos os inputs.
ColumnLayout {
    id: page

    // Chave da aba escolhida; vazio = "Todos".
    property string selected: ""

    spacing: 20

    // Outro preset aberto: as abas são outras, volta para a aba aberta na grade.
    Connections {
        target: App
        function onProjectChanged() { page.selected = App.currentUserGroup }
    }

    Column {
        Layout.fillWidth: true
        spacing: 4
        Text {
            text: qsTr("Abas de inputs")
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 20
            font.weight: Font.DemiBold
        }
        Text {
            width: parent.width
            text: qsTr("Agrupe os inputs como quiser. Um input pode estar em várias abas.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 20

        TabsList {
            Layout.preferredWidth: 240
            Layout.alignment: Qt.AlignTop
            selected: page.selected
            onChosen: key => page.selected = key
        }

        TabEditor {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop
            groupKey: page.selected
            onRemoved: page.selected = ""
        }
    }
}
