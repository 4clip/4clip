pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Dialogs
import QtQuick.Layouts

// Pasta das gravações e nome do arquivo (com variáveis {preset}, {data}, {hora}, {input},
// {contador}).
ColumnLayout {
    id: fields

    property var settings: ({})
    signal fieldChanged(string field, var value)

    spacing: 12

    FolderDialog {
        id: folderPicker
        title: qsTr("Pasta das gravações")
        onAccepted: fields.fieldChanged("folder", App.presets.localPath(selectedFolder))
    }

    FormField {
        Layout.fillWidth: true
        label: qsTr("Pasta das gravações")

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            TTextField {
                Layout.fillWidth: true
                readOnly: true
                mono: true
                text: App.recording.folder
                Accessible.name: qsTr("Pasta das gravações")
            }
            TButton {
                implicitHeight: 36
                text: qsTr("Escolher pasta…")
                onClicked: folderPicker.open()
            }
            TButton {
                implicitHeight: 36
                text: qsTr("Padrão")
                visible: fields.settings.folder !== undefined && fields.settings.folder.length > 0
                onClicked: fields.fieldChanged("folder", "")
            }
        }
    }

    FormField {
        Layout.fillWidth: true
        label: qsTr("Nome do arquivo")
        info: qsTr("{preset} vira o nome do preset, {data} a data e {hora} a hora em que a gravação começou. {input} é o input de cada arquivo do MultiCorder (Program na gravação principal) e {contador} um número que não se repete (001, 002…).")
        status: qsTr("Exemplo: %1").arg(App.recording.example)

        TTextField {
            id: pattern
            Layout.fillWidth: true
            mono: true
            text: fields.settings.namePattern || ""
            Accessible.name: qsTr("Nome do arquivo")
            onEditingFinished: fields.fieldChanged("namePattern", text)
        }

        RowLayout {
            spacing: 6
            Text {
                text: qsTr("Inserir:")
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
            }
            Repeater {
                model: ["{preset}", "{data}", "{hora}", "{input}", "{contador}"]
                TButton {
                    required property string modelData
                    implicitHeight: 28
                    textSize: 12
                    text: modelData
                    onClicked: fields.fieldChanged("namePattern",
                                                   pattern.text + (pattern.text.length > 0 ? "_" : "") + modelData)
                }
            }
        }
    }
}
