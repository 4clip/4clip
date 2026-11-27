import QtQuick
import QtQuick.Layouts

// "Som neste computador": tocar ou não, em qual saída (a padrão do sistema acompanha o macOS ou
// o Windows) e o que toca. Vale só para este computador, não para o preset.
ColumnLayout {
    id: fields

    readonly property ComputerOutputController output: App.computerOutput

    spacing: 10

    TSwitchRow {
        Layout.fillWidth: true
        title: qsTr("Tocar neste computador")
        checked: fields.output.enabled
        onToggled: on => fields.output.setEnabled(on)
    }

    TComboBox {
        Layout.fillWidth: true
        enabled: fields.output.enabled
        Accessible.name: qsTr("Saída do som neste computador")
        model: {
            const choices = [{ id: "", name: qsTr("Saída padrão do sistema · agora: %1").arg(fields.output.defaultName) }]
            for (const device of App.audioSettings.outputDevices)
                choices.push({ id: device.id, name: device.name })
            return choices
        }
        currentIndex: count > 0 ? Math.max(0, indexOfValue(fields.output.device)) : -1
        onActivated: index => fields.output.setDevice(valueAt(index))
    }

    Text {
        text: qsTr("O que toca")
        color: Theme.textButton
        font.family: Theme.sans
        font.pixelSize: 12
        font.weight: Font.DemiBold
    }
    RowLayout {
        Layout.fillWidth: true
        spacing: 6
        // "Só vídeos e músicas" precisa da mixagem própria dos inputs no motor (etapa 3).
        TChoiceButton {
            Layout.fillWidth: true
            enabled: false
            text: qsTr("Só vídeos e músicas")
        }
        TChoiceButton {
            Layout.fillWidth: true
            chosen: true
            text: qsTr("Tudo do Master")
        }
    }
    WarningNote {
        Layout.fillWidth: true
        visible: fields.output.enabled
        text: qsTr("Os microfones e a mesa também tocam aqui. Se este computador vai para o som da igreja, pode dar eco ou microfonia.")
    }
    WarningNote {
        Layout.fillWidth: true
        visible: fields.output.sharedWithHeadphones
        text: qsTr("Os fones já tocam em %1; o som do computador fica calado para não tocar duas vezes.").arg(fields.output.defaultName)
    }
    Text {
        Layout.fillWidth: true
        text: qsTr("Vale só para este computador, não para o preset.")
        color: Theme.textTertiary
        font.family: Theme.sans
        font.pixelSize: 11
        wrapMode: Text.WordWrap
    }
}
