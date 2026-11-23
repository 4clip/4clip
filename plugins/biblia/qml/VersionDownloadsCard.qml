pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import TakeUi

// Versões da Bíblia do Meu Hinário (sem conta) e as baixadas: nome, sigla, revisão, selo
// "parcial", estado e o botão do momento. Atualizar uma versão baixada fica desligado enquanto
// um input Bíblia está no ar (`versions.updateBlocked`). Licença e atribuição da versão não
// aparecem (pedido do usuário). `versions`: o VersionsPanel do plugin (controller.versions).
ColumnLayout {
    id: root

    required property var versions

    spacing: 8

    Text {
        Layout.fillWidth: true
        visible: root.versions.versions.count === 0 && root.versions.catalogOffline
        text: qsTr("Sem internet: a lista de versões aparece quando o Take se conectar.")
        color: Theme.warningText
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    Repeater {
        model: root.versions.versions

        Rectangle {
            id: row

            required property string versionId
            required property string name
            required property string abbreviation
            required property string revision
            required property bool partial
            // "state" é também propriedade do Item: o papel vem pelo `model`.
            required property var model
            required property string sizeText
            required property string error
            readonly property string status: row.model.state
            readonly property bool installed: status === "installed" || status === "update"

            Layout.fillWidth: true
            implicitHeight: content.implicitHeight + 20
            radius: Theme.radiusControl
            color: Theme.card
            border.color: row.error.length > 0 ? Theme.dangerBorder : Theme.cardBorder

            ColumnLayout {
                id: content
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.leftMargin: 12
                anchors.rightMargin: 10
                spacing: 4

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Text {
                            Layout.fillWidth: true
                            text: row.name
                            color: Theme.text
                            font.family: Theme.sans
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                            elide: Text.ElideRight
                        }
                        Text {
                            Layout.fillWidth: true
                            text: row.partial ? qsTr("%1 · revisão %2 · parcial").arg(row.abbreviation).arg(row.revision)
                                              : qsTr("%1 · revisão %2").arg(row.abbreviation).arg(row.revision)
                            color: Theme.textSecondary
                            font.family: Theme.sans
                            font.pixelSize: 11
                            elide: Text.ElideRight
                        }
                    }
                    Text {
                        visible: row.installed && row.sizeText.length > 0
                        text: row.sizeText
                        color: Theme.textTertiary
                        font.family: Theme.mono
                        font.pixelSize: 11
                    }
                    TButton {
                        implicitHeight: 36
                        visible: !row.installed
                        enabled: row.status !== "downloading"
                        text: row.status === "downloading" ? qsTr("Baixando…") : qsTr("Baixar")
                        onClicked: root.versions.download(row.versionId)
                    }
                    TButton {
                        implicitHeight: 36
                        visible: row.status === "update"
                        enabled: !root.versions.updateBlocked
                        text: qsTr("Atualizar")
                        onClicked: root.versions.download(row.versionId)
                    }
                    TButton {
                        implicitHeight: 36
                        visible: row.installed
                        text: qsTr("Remover")
                        ink: Theme.dangerText
                        onClicked: root.versions.remove(row.versionId)
                    }
                }
                Text {
                    Layout.fillWidth: true
                    visible: row.status === "update" && root.versions.updateBlocked
                    text: qsTr("Tire a Bíblia do ar para atualizar a versão.")
                    color: Theme.warningText
                    font.family: Theme.sans
                    font.pixelSize: 11
                    wrapMode: Text.WordWrap
                }
                Text {
                    Layout.fillWidth: true
                    visible: row.error.length > 0
                    text: row.error
                    color: Theme.dangerText
                    font.family: Theme.sans
                    font.pixelSize: 11
                    wrapMode: Text.WordWrap
                }
            }
        }
    }
}
