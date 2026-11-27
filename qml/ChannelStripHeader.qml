import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Topo da faixa do mixer: o nome (botão plano que abre o popover do canal) e, embaixo, de onde
// vem o som ("Scarlett · 1-2", "Padrão", "Desconectado"). O Master não edita: "Master" e
// "Tudo junto".
ColumnLayout {
    id: header

    required property string name
    required property bool isMaster
    required property string device
    required property string deviceName
    required property int deviceInputs
    required property bool deviceBuiltIn
    required property int sourceState

    readonly property bool unavailable: sourceState !== AudioModel.SourceReady
    signal editRequested

    spacing: 0

    function sourceText() {
        switch (sourceState) {
        case AudioModel.SourceDisconnected: return qsTr("Desconectado")
        case AudioModel.SourceNotFound: return qsTr("Não encontrado")
        case AudioModel.SourceNoPermission: return qsTr("Sem permissão")
        }
        if (device === "default")
            return qsTr("Padrão")
        // "Mac" é o nome do computador, não texto a traduzir.
        const shortName = deviceBuiltIn && Qt.platform.os === "osx" ? "Mac" : deviceName.split(" ")[0]
        return deviceInputs > 1 ? qsTr("%1 · 1-2").arg(shortName) : shortName
    }

    function tipText() {
        if (device === "default")
            return qsTr("Este canal usa a entrada padrão do sistema. Clique no nome para escolher a mesa ou a interface.")
        return deviceName.length > 0 ? qsTr("%1 · %2, entradas 1 e 2").arg(name).arg(deviceName) : name
    }

    Text {
        Layout.fillWidth: true
        Layout.preferredHeight: 28
        visible: header.isMaster
        text: header.name
        color: Theme.text
        font.family: Theme.sans
        font.pixelSize: 11
        font.weight: Font.DemiBold
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    TButton {
        id: nameButton
        Layout.fillWidth: true
        implicitHeight: 28
        visible: !header.isMaster
        leftPadding: 4
        rightPadding: 4
        textSize: 11
        fill: "transparent"
        stroke: "transparent"
        text: header.name
        Accessible.name: qsTr("Editar canal %1").arg(header.name)
        ToolTip.visible: hovered
        ToolTip.delay: 600
        ToolTip.text: header.tipText()
        onClicked: header.editRequested()

        LineIcon {
            anchors.right: parent.right
            anchors.rightMargin: 3
            anchors.verticalCenter: parent.verticalCenter
            visible: nameButton.hovered && header.width > 80
            size: 10
            strokeWidth: 2
            color: Theme.textSecondary
            path: "M4 20h4L18.5 9.5a2.1 2.1 0 0 0-3-3L5 17v3z M13.5 6.5l3 3"
        }
    }

    Text {
        Layout.fillWidth: true
        Layout.preferredHeight: 13
        text: header.isMaster ? qsTr("Tudo junto") : header.sourceText()
        color: header.unavailable && !header.isMaster ? Theme.warningText : Theme.textTertiary
        font.family: Theme.sans
        font.pixelSize: 10
        horizontalAlignment: Text.AlignHCenter
        elide: Text.ElideRight
    }
}
