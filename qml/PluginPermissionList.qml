pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// O que o plugin pode acessar, em linguagem simples: [{permission, text, reason?}].
ColumnLayout {
    id: list

    property var permissions: []

    spacing: 4

    Text {
        text: list.permissions.length > 0 ? qsTr("O que ele pode acessar") : qsTr("Não pede nenhuma permissão.")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        font.weight: Font.DemiBold
    }

    Repeater {
        model: list.permissions

        ColumnLayout {
            id: item
            required property var modelData
            Layout.fillWidth: true
            spacing: 1

            Text {
                Layout.fillWidth: true
                text: "• %1".arg(item.modelData.text)
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
            Text {
                Layout.fillWidth: true
                Layout.leftMargin: 10
                visible: (item.modelData.reason ?? "").length > 0
                text: item.modelData.reason ?? ""
                color: Theme.textTertiary
                font.family: Theme.sans
                font.pixelSize: 11
                wrapMode: Text.WordWrap
            }
        }
    }
}
