import QtQuick
import QtQuick.Layouts

// Faixa amarela das telas Transmissão, Atalhos e Saídas quando o preset aberto não guarda aquela
// parte (PresetParts, escolhida no Salvar preset): o que muda na tela não vai para o arquivo.
// "Incluir no preset" passa a guardá-la a partir do próximo salvamento (o automático incluso).
Rectangle {
    id: notice

    // "streaming", "shortcuts" ou "outputs" (os nomes de App.presets.parts).
    required property string part
    required property string text

    visible: App.presets.parts.indexOf(part) < 0
    implicitHeight: row.implicitHeight + 20
    radius: Theme.radiusControl
    color: Theme.warningBg
    border.color: Theme.warningBorder
    Accessible.role: Accessible.AlertMessage
    Accessible.name: notice.text

    RowLayout {
        id: row
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 8
        spacing: 10

        Text {
            Layout.fillWidth: true
            text: notice.text
            color: Theme.warningText
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
        TButton {
            implicitHeight: 36
            textSize: 12
            text: qsTr("Incluir no preset")
            onClicked: App.presets.includePart(notice.part)
        }
    }
}
