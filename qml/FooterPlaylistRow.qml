pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Um item da Playlist do rodapé: posição na lista, número do input na grade e nome (dois inputs
// com o mesmo nome se distinguem pelo número), tempo editável, subir, descer e tirar. O item que
// a Playlist pôs no ar fica aceso.
Rectangle {
    id: row

    required property int index
    required property int inputId
    required property int number
    required property string name
    required property string duration
    required property bool current
    property int total: 0

    implicitHeight: 40
    radius: Theme.radiusControl
    color: current ? Theme.selected : Theme.card
    border.color: current ? Theme.accent : Theme.cardBorder

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 4
        spacing: 6

        Text {
            text: String(row.index + 1).padStart(2, "0")
            color: row.current ? Theme.accentText : Theme.textTertiary
            font.family: Theme.mono
            font.pixelSize: 11
        }
        Text {
            text: String(row.number)
            color: row.current ? Theme.accentText : Theme.textSecondary
            font.family: Theme.mono
            font.pixelSize: 12
            font.weight: Font.DemiBold
            Accessible.name: qsTr("Input %1").arg(row.number)
        }
        Text {
            Layout.fillWidth: true
            text: row.name
            color: row.current ? Theme.selectedText : Theme.text
            font.family: Theme.sans
            font.pixelSize: 12
            font.weight: Font.DemiBold
            elide: Text.ElideRight
        }
        TTextField {
            id: timeField
            implicitWidth: 64
            implicitHeight: 28
            mono: true
            font.pixelSize: 12
            horizontalAlignment: TextInput.AlignHCenter
            Accessible.name: qsTr("Tempo de %1 na Playlist").arg(row.name)
            onEditingFinished: {
                App.playlist.setDuration(row.index, text)
                text = row.duration
            }

            Binding on text {
                when: !timeField.activeFocus
                value: row.duration
            }
        }
        RowButton {
            glyph: "↑"
            enabled: row.index > 0
            Accessible.name: qsTr("Subir %1 na Playlist").arg(row.name)
            onClicked: App.playlist.move(row.index, row.index - 1)
        }
        RowButton {
            glyph: "↓"
            enabled: row.index < row.total - 1
            Accessible.name: qsTr("Descer %1 na Playlist").arg(row.name)
            onClicked: App.playlist.move(row.index, row.index + 1)
        }
        RowButton {
            glyph: "×"
            Accessible.name: qsTr("Tirar %1 da Playlist").arg(row.name)
            onClicked: App.playlist.remove(row.index)
        }
    }

    // Botão só com símbolo: 36 px de alvo, o nome vai para o leitor de tela.
    component RowButton: TButton {
        property string glyph

        implicitWidth: 36
        implicitHeight: 36
        leftPadding: 0
        rightPadding: 0
        textSize: 14
        text: glyph
        fill: "transparent"
        stroke: "transparent"
        ink: Theme.textSecondary
    }
}
