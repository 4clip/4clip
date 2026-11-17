import QtQuick

// Prévia do input antes de adicionar: texto e imagem aparecem de verdade; câmera, tela
// e vídeo mostram o que foi escolhido (o quadro ao vivo aparece no cartão depois).
Rectangle {
    id: root

    property InputDraftState form
    readonly property bool isText: form.kind === InputKind.Title || form.kind === InputKind.Hymnal
                                   || form.kind === InputKind.Bible
    readonly property string file: form.setting("file", "")

    implicitHeight: Math.round(width * 9 / 16)
    radius: 6
    color: isText ? "#0F1A2E" : "#000000"
    border.color: Theme.panelBorder
    clip: true

    Image {
        visible: root.form.kind === InputKind.Image && root.file.length > 0
        anchors.fill: parent
        anchors.margins: 1
        source: visible ? "file://" + root.file : ""
        fillMode: root.form.setting("fit", "contain") === "fill" ? Image.Stretch : Image.PreserveAspectFit
        asynchronous: true
    }

    Column {
        visible: root.isText
        anchors.centerIn: parent
        width: parent.width * 0.86
        spacing: 6

        Text {
            width: parent.width
            text: root.form.value("slideTitle", "")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.DemiBold
            font.letterSpacing: 1
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
        }
        Text {
            width: parent.width
            text: root.form.value("slideText", "")
            color: "#FFFFFF"
            font.family: Theme.sans
            font.pixelSize: 15
            font.weight: Font.DemiBold
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            maximumLineCount: 4
            elide: Text.ElideRight
        }
    }

    Text {
        visible: !root.isText && !(root.form.kind === InputKind.Image && root.file.length > 0)
        anchors.centerIn: parent
        width: parent.width - 32
        text: root.form.value("sourceLabel", "").length > 0
              ? qsTr("%1\n\nO quadro ao vivo aparece no cartão depois de adicionar.").arg(root.form.value("sourceLabel", ""))
              : qsTr("Escolha a fonte ao lado.")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
    }
}
