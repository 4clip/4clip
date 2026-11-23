pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Uma seção de modelos da coluna "Começar": rótulo e um cartão por modelo.
// `templates`: itens de App.presets.templates ({key, name, description, tags, section}).
ColumnLayout {
    id: section

    required property string label
    required property var templates
    signal chosen(string key)

    Layout.fillWidth: true
    spacing: 12

    PresetSectionLabel { label: section.label }

    Repeater {
        model: section.templates

        PresetStartButton {
            required property var modelData
            title: modelData.name
            caption: modelData.description
            tags: modelData.tags
            onClicked: section.chosen(modelData.key)
        }
    }
}
