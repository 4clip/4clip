import QtQuick
import QtQuick.Layouts

// Faixa de aviso do diálogo de atualização: sucesso, aviso (algo no ar) ou erro.
Rectangle {
    id: note

    enum Tone { Success, Warning, Danger }

    property int tone: UpdateNote.Tone.Warning
    property string text

    implicitHeight: label.implicitHeight + 20
    radius: Theme.radiusControl
    color: tone === UpdateNote.Tone.Success ? Theme.successBg : tone === UpdateNote.Tone.Danger ? Theme.dangerBg : Theme.warningBg
    border.color: tone === UpdateNote.Tone.Success ? Theme.successBorder
                : tone === UpdateNote.Tone.Danger ? Theme.dangerBorder : Theme.warningBorder
    Accessible.role: Accessible.StaticText
    Accessible.name: note.text

    Text {
        id: label
        x: 12
        y: 10
        width: parent.width - 24
        text: note.text
        color: note.tone === UpdateNote.Tone.Success ? Theme.success
             : note.tone === UpdateNote.Tone.Danger ? Theme.dangerText : Theme.warningText
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }
}
