import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Linha de um evento no diálogo Novo webhook: caixa de marcar, rótulo e nome técnico. Clicar no
// nome mostra o exemplo à direita ("EXEMPLO"). Indisponível: caixa desligada e o motivo à direita;
// se o webhook já o assinava (plugin desativado), a caixa ainda deixa desmarcar.
Rectangle {
    id: row

    required property var event // {name, label, when, available, reason}
    property bool checked: false
    property bool focused: false
    signal toggled(bool on)
    signal focusRequested

    implicitHeight: 44
    color: focused ? Theme.selected : "transparent"

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 10
        spacing: 10

        CheckBox {
            id: box
            enabled: row.event.available || row.checked
            checked: row.checked
            padding: 0
            implicitWidth: 28
            implicitHeight: 36
            opacity: enabled ? 1 : 0.45
            Accessible.name: row.event.label
            onToggled: row.toggled(checked)

            indicator: Rectangle {
                x: 4
                y: (box.height - height) / 2
                implicitWidth: 20
                implicitHeight: 20
                radius: 5
                color: box.checked ? Theme.primary : Theme.field
                border.width: box.visualFocus ? 2 : 1.5
                border.color: box.visualFocus ? Theme.accentText : (box.checked ? Theme.accent : Theme.neutralDot)

                Text {
                    anchors.centerIn: parent
                    visible: box.checked
                    text: "✓"
                    color: Theme.textOnPrimary
                    font.pixelSize: 13
                    font.weight: Font.Bold
                }
            }
            contentItem: Item {}
        }

        // O nome é um botão: mostra o exemplo do evento sem marcá-lo.
        AbstractButton {
            id: nameButton
            Layout.fillWidth: true
            Layout.fillHeight: true
            focusPolicy: Qt.TabFocus
            Accessible.name: qsTr("Ver exemplo de %1").arg(row.event.label)
            onClicked: row.focusRequested()

            contentItem: Item {
                Column {
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width
                    spacing: 1
                    Text {
                        width: parent.width
                        text: row.event.label
                        color: row.event.available ? Theme.text : Theme.textSecondary
                        font.family: Theme.sans
                        font.pixelSize: 13
                        elide: Text.ElideRight
                    }
                    Text {
                        width: parent.width
                        text: row.event.name
                        color: Theme.textSecondary
                        font.family: Theme.mono
                        font.pixelSize: 11
                        elide: Text.ElideRight
                    }
                }
            }
            background: Rectangle {
                color: "transparent"
                border.width: nameButton.visualFocus ? 2 : 0
                border.color: Theme.accentText
                radius: 4
            }
        }

        Text {
            visible: row.focused || !row.event.available
            // O motivo quebra em duas linhas para não engolir o nome do evento.
            Layout.maximumWidth: 120
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignRight
            lineHeight: 0.95
            text: row.event.available ? qsTr("EXEMPLO") : row.event.reason
            color: row.event.available ? Theme.accentText : Theme.textTertiary
            font.family: Theme.sans
            font.pixelSize: row.event.available ? 11 : 12
            font.weight: row.event.available ? Font.Bold : Font.Normal
            font.letterSpacing: row.event.available ? 0.6 : 0
        }
    }
}
