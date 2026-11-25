import QtQuick
import QtQuick.Layouts

// Resultado de "Localizar…" (App.missingMedia.locate*): verde quando achou, amarelo quando
// o arquivo escolhido não serve. `savedText` diz onde a troca já valeu (no .4clip, no input).
Rectangle {
    id: note

    // {status, file, others}; vazio esconde.
    property var result: ({})
    property string savedText
    readonly property string status: result.status || ""
    readonly property bool ok: status === "found" || status === "otherName"

    // "failed" vai para o aviso de erro do App; "notUsed" (aviso velho) só relê a lista.
    visible: ok || status === "otherType" || status === "missing"
    implicitHeight: label.implicitHeight + 20
    radius: Theme.radiusControl
    color: ok ? Theme.successBg : Theme.warningBg
    border.color: ok ? Theme.successBorder : Theme.warningBorder
    Accessible.role: Accessible.AlertMessage
    Accessible.name: label.text

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        spacing: 10

        Text {
            text: note.ok ? "✓" : "⚠"
            color: note.ok ? Theme.success : Theme.warningText
            font.pixelSize: 14
            font.weight: Font.Bold
        }
        Text {
            id: label
            Layout.fillWidth: true
            text: note.ok ? [note.foundText(), note.savedText, note.othersText(), note.waitingText()].filter(t => t.length > 0).join(" ")
                          : note.refusalText()
            color: note.ok ? Theme.success : Theme.warningText
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WrapAtWordBoundaryOrAnywhere
        }
    }

    function foundText() {
        return status === "otherName" ? qsTr("Encontrado em %1, com outro nome: confira se é o arquivo certo.").arg(result.file)
                                      : qsTr("Encontrado em %1.").arg(result.file)
    }
    function othersText() {
        if (!result.others)
            return ""
        return result.others === 1 ? qsTr("Mais 1 arquivo faltando foi achado junto.")
                                   : qsTr("Mais %1 arquivos faltando foram achados junto.").arg(result.others)
    }
    function waitingText() {
        if (!result.waiting)
            return ""
        return result.waiting === 1 ? qsTr("Um input trocado está no ar: o arquivo novo entra quando ele sair do ar.")
                                    : qsTr("%1 inputs trocados estão no ar: o arquivo novo entra quando eles saírem do ar.").arg(result.waiting)
    }
    function refusalText() {
        return status === "otherType" ? qsTr("Esse arquivo é de outro tipo (por exemplo, imagem no lugar de vídeo). Escolha o arquivo certo.")
                                      : qsTr("Esse arquivo não existe mais. Escolha outro.")
    }
}
