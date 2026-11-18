pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import TakeUi

// Uma linha da tabela "Permissões por token" (mockup ApiWebsocket): nome (duplo clique ou o
// lápis renomeia), token mascarado, uma caixa por permissão e Revogar. O principal usa a mesma
// linha, só para ler: ele pode tudo e não sai.
RowLayout {
    id: row

    required property string tokenId
    required property string name
    required property string masked
    required property var permissions // chaves concedidas ("read", "inputs"...)

    property ApiTokenRegistry registry
    property bool principal: false
    // [{key, label}] na ordem das colunas.
    property var columns: []
    property int scopeColumn: 96
    property int actionsWidth: 72
    signal revokeRequested(string tokenId, string name)

    Layout.minimumHeight: 48
    spacing: 8

    ColumnLayout {
        Layout.fillWidth: true
        Layout.minimumWidth: 0
        spacing: 1

        RundownInlineEdit {
            id: nameEdit
            Layout.fillWidth: true
            text: row.principal ? qsTr("Principal") : row.name
            editable: !row.principal
            pixelSize: 13
            weight: Font.DemiBold
            accessibleName: qsTr("Nome do token")
            maximumLength: row.registry ? row.registry.maxNameLength : 32767
            onCommitted: text => row.registry.rename(row.tokenId, text)
        }
        Text {
            Layout.fillWidth: true
            text: row.masked
            color: Theme.textSecondary
            font.family: Theme.mono
            font.pixelSize: 11
            elide: Text.ElideRight
        }
    }

    Repeater {
        model: row.columns

        Item {
            id: cell
            required property var modelData
            Layout.preferredWidth: row.scopeColumn
            implicitHeight: 36

            ApiPermissionBox {
                anchors.centerIn: parent
                on: row.principal || row.permissions.indexOf(cell.modelData.key) >= 0
                // O principal pode tudo: as caixas só mostram isso.
                enabled: !row.principal
                Accessible.name: qsTr("%1: %2").arg(nameEdit.text).arg(cell.modelData.label)
                onChangeRequested: on => row.registry.setPermission(row.tokenId, cell.modelData.key, on)
            }
        }
    }

    RowLayout {
        Layout.preferredWidth: row.actionsWidth
        spacing: 0
        opacity: row.principal ? 0 : 1
        enabled: !row.principal

        IconAction {
            text: "✎"
            Accessible.name: qsTr("Renomear %1").arg(row.name)
            onClicked: nameEdit.startEditing()
        }
        IconAction {
            text: "✕"
            ink: Theme.dangerText
            Accessible.name: qsTr("Revogar %1").arg(row.name)
            onClicked: row.revokeRequested(row.tokenId, row.name)
        }
    }

    component IconAction: TButton {
        implicitWidth: 36
        implicitHeight: 36
        leftPadding: 0
        rightPadding: 0
        textSize: 14
        fill: "transparent"
        stroke: "transparent"
    }
}
