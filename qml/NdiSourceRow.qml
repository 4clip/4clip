import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Uma fonte da lista "Fontes NDI na rede" (AddNetwork.dc.html): rádio, nome da máquina, nome da
// fonte e IP. Os papéis vêm do NdiSourceModel; quem grava a escolha é a NdiSourceList.
AbstractButton {
    id: row

    required property string name
    required property string machine
    required property string sourceName
    required property string address
    required property bool ownOutput
    property string chosenName
    property int addressWidth: 128
    readonly property bool isChosen: chosenName === name

    implicitHeight: Math.max(48, rowContent.implicitHeight + 12)
    leftPadding: 12
    rightPadding: 12
    focusPolicy: Qt.TabFocus
    Accessible.role: Accessible.RadioButton
    Accessible.checkable: true
    Accessible.checked: isChosen
    Accessible.name: name

    background: Rectangle {
        color: row.isChosen ? Theme.selected : Theme.card
        border.width: row.visualFocus ? 2 : 0
        border.color: Theme.accentText

        Rectangle { width: parent.width; height: 1; color: Theme.cardBorder }
        Rectangle { width: 3; height: parent.height; color: Theme.accent; visible: row.isChosen }
    }

    contentItem: RowLayout {
        id: rowContent
        spacing: 10

        NdiRadioMark { checked: row.isChosen }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 1

            Text {
                Layout.fillWidth: true
                text: row.machine
                color: Theme.text
                font.family: Theme.mono
                font.pixelSize: 12
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }
            Text {
                Layout.fillWidth: true
                visible: row.sourceName.length > 0
                text: row.sourceName
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                elide: Text.ElideRight
            }
            // Escolher continua permitido (útil vindo de outro 4clip); no mesmo 4clip, a imagem
            // volta em eco, e o aviso diz isso de relance.
            Text {
                visible: row.ownOutput
                text: qsTr("Saída deste 4clip")
                color: Theme.warningText
                font.family: Theme.sans
                font.pixelSize: 11
            }
        }

        // Só o IP, como no mockup (a porta não ajuda o operador).
        Text {
            Layout.preferredWidth: row.addressWidth
            text: row.address.length > 0 ? row.address.replace(/:\d+$/, "") : "—"
            color: Theme.textButton
            font.family: Theme.mono
            font.pixelSize: 12
            elide: Text.ElideRight
        }
    }
}
