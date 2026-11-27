import QtQuick
import QtQuick.Layouts

// Uma linha de "De onde vem o som": ícone, nome, legenda ("USB · 2 entradas"), selos ("Com som
// agora", "Já usado em Púlpito") e o medidor da escuta. Escolha única (radio).
TButton {
    id: row

    required property string deviceId
    required property string name
    required property int inputs
    required property bool builtIn
    required property int kind
    required property real levelDb
    required property bool hasSound
    required property bool silent
    property bool chosen: false
    property string usedBy: ""

    readonly property bool isDefault: kind === AudioInputListModel.KindDefault
    readonly property bool isMissing: kind === AudioInputListModel.KindMissing

    implicitHeight: 44
    leftPadding: 10
    rightPadding: 10
    fill: chosen ? Theme.selected : "transparent"
    stroke: chosen ? Theme.accent : Theme.cardBorder
    Accessible.role: Accessible.RadioButton
    Accessible.checkable: true
    Accessible.checked: chosen
    Accessible.name: title()

    function title() {
        if (isDefault)
            return qsTr("Entrada padrão do sistema")
        return isMissing ? qsTr("%1 (desconectado)").arg(name) : name
    }

    function caption() {
        if (isDefault) {
            const follows = Qt.platform.os === "osx" ? qsTr("Segue o que estiver escolhido no macOS")
                          : Qt.platform.os === "windows" ? qsTr("Segue o que estiver escolhido no Windows")
                          : qsTr("Segue o que estiver escolhido no sistema")
            return name.length > 0 ? qsTr("%1 · agora: %2").arg(follows).arg(name) : follows
        }
        const kindText = builtIn ? qsTr("Embutido") : qsTr("USB")
        return qsTr("%1 · %n entrada(s)", "", inputs).arg(kindText)
    }

    function iconPath() {
        if (isDefault)
            return "M12 3a9 9 0 1 0 0 18a9 9 0 1 0 0-18zM12 7v5l3 2"
        if (builtIn)
            return "M12 3a3 3 0 0 0-3 3v6a3 3 0 0 0 6 0V6a3 3 0 0 0-3-3zM5 11a7 7 0 0 0 14 0M12 18v3"
        return inputs > 2 ? "M3 7h18v10H3zM7 11v2M11 11v2M15 11v2M19 11v2"
                          : "M9 3v5M15 3v5M6 8h12v3a6 6 0 0 1-12 0zM12 17v4"
    }

    contentItem: RowLayout {
        spacing: 10

        LineIcon {
            size: 16
            color: row.isMissing ? Theme.warning : (row.chosen ? Theme.accentText : Theme.textSecondary)
            path: row.iconPath()
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            Text {
                Layout.fillWidth: true
                text: row.title()
                color: row.isMissing ? Theme.warningText : Theme.text
                font.family: Theme.sans
                font.pixelSize: 12
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }
            Text {
                Layout.fillWidth: true
                visible: !row.isMissing
                text: row.caption()
                color: Theme.textTertiary
                font.family: Theme.sans
                font.pixelSize: 11
                elide: Text.ElideRight
            }
            Row {
                spacing: 4
                visible: row.hasSound || row.usedBy.length > 0

                Badge {
                    visible: row.hasSound
                    text: qsTr("Com som agora")
                    ink: Theme.success
                    fill: Theme.successBg
                    edge: Theme.successBorder
                }
                Badge {
                    visible: row.usedBy.length > 0
                    text: qsTr("Já usado em %1").arg(row.usedBy)
                }
            }
        }
        // Medidor horizontal da escuta, nas cores do AudioMeter.
        Rectangle {
            Layout.preferredWidth: 64
            Layout.preferredHeight: 6
            radius: 3
            color: Theme.field
            Rectangle {
                width: parent.width * Math.max(0, Math.min(1, (row.levelDb + 60) / 60))
                height: parent.height
                radius: 3
                color: row.levelDb > -6 ? Theme.levelBad : Theme.levelGood
            }
        }
    }

    component Badge: Rectangle {
        property alias text: label.text
        property color ink: Theme.textSecondary
        property color fill: Theme.button
        property color edge: Theme.fieldBorder

        implicitWidth: label.implicitWidth + 10
        implicitHeight: 15
        radius: 4
        color: fill
        border.color: edge
        Text {
            id: label
            anchors.centerIn: parent
            color: parent.ink
            font.family: Theme.sans
            font.pixelSize: 10
            font.weight: Font.DemiBold
        }
    }
}
