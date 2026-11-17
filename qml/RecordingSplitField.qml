pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Dividir a gravação em partes, por tamanho ou por tempo.
FormField {
    id: field

    property var settings: ({})
    signal fieldChanged(string field, var value)

    label: qsTr("Dividir arquivo")
    info: qsTr("Dividir protege a gravação: se o computador travar, você perde só o último pedaço. Os arquivos emendam sem cortes.")

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        Repeater {
            model: [{ key: "none", label: qsTr("Não dividir") },
                    { key: "size", label: qsTr("Por tamanho") },
                    { key: "time", label: qsTr("Por tempo") }]
            TChoiceButton {
                required property var modelData
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                text: modelData.label
                chosen: field.settings.split === modelData.key
                onClicked: field.fieldChanged("split", modelData.key)
            }
        }
    }

    TComboBox {
        Layout.fillWidth: true
        visible: field.settings.split === "size"
        model: [{ id: 2, name: qsTr("A cada 2 GB") }, { id: 4, name: qsTr("A cada 4 GB") },
                { id: 10, name: qsTr("A cada 10 GB") }]
        currentIndex: count > 0 ? indexOfValue(field.settings.splitGigabytes) : -1
        Accessible.name: qsTr("Tamanho de cada parte")
        onActivated: field.fieldChanged("splitGigabytes", currentValue)
    }

    TComboBox {
        Layout.fillWidth: true
        visible: field.settings.split === "time"
        model: [{ id: 15, name: qsTr("A cada 15 minutos") }, { id: 30, name: qsTr("A cada 30 minutos") },
                { id: 60, name: qsTr("A cada 60 minutos") }]
        currentIndex: count > 0 ? indexOfValue(field.settings.splitMinutes) : -1
        Accessible.name: qsTr("Duração de cada parte")
        onActivated: field.fieldChanged("splitMinutes", currentValue)
    }
}
