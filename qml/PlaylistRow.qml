import QtQuick
import QtQuick.Layouts

// Linha de um item da Lista/Playlist: tipo, nome do arquivo, duração (imagens) e ações.
Rectangle {
    id: row

    property int position
    property string file
    property real seconds: 8
    property bool isFirst
    property bool isLast

    signal moveRequested(int delta)
    signal removeRequested()
    signal secondsEdited(real value)

    readonly property string type: App.inputLibrary.mediaType(file)
    readonly property string typeLabel: type === "image" ? qsTr("Imagem")
                                      : type === "video" ? qsTr("Vídeo")
                                      : type === "audio" ? qsTr("Áudio") : qsTr("Não suportado")

    component RowButton: TButton {
        implicitWidth: 30
        implicitHeight: 30
        leftPadding: 0
        rightPadding: 0
        textSize: 13
    }

    implicitHeight: 48
    radius: Theme.radiusControl
    color: Theme.card
    border.color: type.length > 0 ? Theme.cardBorder : Theme.dangerBorder

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 6
        spacing: 8

        Text {
            text: row.position + 1
            color: Theme.textTertiary
            font.family: Theme.mono
            font.pixelSize: 12
        }

        Column {
            Layout.fillWidth: true
            spacing: 1
            Text {
                width: parent.width
                text: row.file.split("/").pop()
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 13
                font.weight: Font.DemiBold
                elide: Text.ElideMiddle
            }
            Text {
                text: row.typeLabel
                color: row.type.length > 0 ? Theme.textSecondary : Theme.dangerText
                font.family: Theme.sans
                font.pixelSize: 11
            }
        }

        TTextField {
            visible: row.type === "image"
            Layout.preferredWidth: 56
            implicitHeight: 30
            mono: true
            text: row.seconds
            horizontalAlignment: Text.AlignRight
            validator: DoubleValidator { bottom: 1; top: 600; decimals: 1 }
            Accessible.name: qsTr("Segundos na tela")
            onEditingFinished: if (acceptableInput) row.secondsEdited(Number(text))
        }
        Text {
            visible: row.type === "image"
            text: qsTr("s")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
        }

        RowButton {
            text: "↑"
            enabled: !row.isFirst
            Accessible.name: qsTr("Subir")
            onClicked: row.moveRequested(-1)
        }
        RowButton {
            text: "↓"
            enabled: !row.isLast
            Accessible.name: qsTr("Descer")
            onClicked: row.moveRequested(+1)
        }
        RowButton {
            text: "×"
            fill: Theme.dangerBg
            stroke: Theme.dangerBorder
            ink: Theme.dangerText
            Accessible.name: qsTr("Remover da lista")
            onClicked: row.removeRequested()
        }
    }
}
