pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Campos do Stinger: vídeo com transparência, ponto de corte (ms ou % do vídeo) e trilha opcional.
// `spec` no formato de App.transitions.buttons; cada mudança sai em `edited(campo, valor)`.
ColumnLayout {
    id: fields

    property var spec: ({})
    signal edited(string field, var value)

    readonly property bool inPercent: spec.cutPointUnit !== "ms"

    spacing: 14

    TransitionFileField {
        Layout.fillWidth: true
        label: qsTr("Vídeo do stinger")
        info: qsTr("Um vídeo com fundo transparente (MOV ProRes 4444 ou WebM) que passa por cima da troca. A duração da transição é a do vídeo.")
        dialogTitle: qsTr("Escolher vídeo do stinger")
        nameFilters: [qsTr("Vídeo com transparência (*.mov *.webm *.mkv *.mp4)")]
        path: fields.spec.videoPath || ""
        status: fields.spec.videoMissing ? qsTr("Arquivo não encontrado. Até ele voltar, a transição é feita com Fade.")
              : fields.spec.needsVideo ? qsTr("Sem vídeo, a transição é feita com Fade.") : ""
        statusIsWarning: true
        onPicked: url => fields.edited("video", url)
        onCleared: fields.edited("video", "")
    }

    FormField {
        Layout.fillWidth: true
        label: qsTr("Ponto de corte")
        info: qsTr("Quando o program troca por baixo do vídeo. Escolha o momento em que o stinger cobre a tela toda.")

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            TTextField {
                id: cutPoint
                Layout.preferredWidth: 110
                mono: true
                text: String(fields.spec.cutPoint !== undefined ? fields.spec.cutPoint : "")
                inputMethodHints: Qt.ImhDigitsOnly
                validator: IntValidator { bottom: 0; top: fields.inPercent ? 100 : 60000 }
                Accessible.name: qsTr("Ponto de corte")
                onEditingFinished: fields.edited("cutPoint", parseInt(text, 10) || 0)
            }
            TChoiceButton {
                implicitWidth: 64
                text: qsTr("%")
                chosen: fields.inPercent
                Accessible.name: qsTr("Em porcentagem do vídeo")
                onClicked: fields.edited("cutPointUnit", "percent")
            }
            TChoiceButton {
                implicitWidth: 64
                text: qsTr("ms")
                chosen: !fields.inPercent
                Accessible.name: qsTr("Em milissegundos")
                onClicked: fields.edited("cutPointUnit", "ms")
            }
            Item { Layout.fillWidth: true }
        }
    }

    TransitionFileField {
        Layout.fillWidth: true
        label: qsTr("Trilha (opcional)")
        info: qsTr("Um som que toca no Master junto com o stinger. Sem trilha, toca só o som do próprio vídeo, se houver.")
        dialogTitle: qsTr("Escolher trilha do stinger")
        nameFilters: [qsTr("Áudio (*.wav *.mp3 *.aac *.m4a *.ogg)")]
        placeholder: qsTr("Sem trilha")
        path: fields.spec.audioPath || ""
        status: fields.spec.audioMissing ? qsTr("Arquivo não encontrado.") : ""
        statusIsWarning: true
        onPicked: url => fields.edited("audio", url)
        onCleared: fields.edited("audio", "")
    }
}
