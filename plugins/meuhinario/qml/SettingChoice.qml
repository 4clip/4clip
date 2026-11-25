pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import FourclipUi

// Escolha da configuração de apresentação (vem da conta do Meu Hinário).
ColumnLayout {
    id: choice

    required property var settings // [{id, name, isDefault, lowerThird, linesPerSlide}]
    property int current: 0
    signal chosen(int settingId)

    spacing: 6

    Repeater {
        model: choice.settings

        TButton {
            required property var modelData
            readonly property bool selected: modelData.id === choice.current

            Layout.fillWidth: true
            implicitHeight: 48
            alignLeft: true
            text: modelData.isDefault ? qsTr("%1 (padrão)").arg(modelData.name) : modelData.name
            subtitle: (modelData.lowerThird ? qsTr("Sobre a câmera (overlay)") : qsTr("Tela cheia (telão)"))
                      + " · " + qsTr("%n linha(s) por tela", "", modelData.linesPerSlide)
            fill: selected ? Theme.selected : Theme.button
            stroke: selected ? Theme.accent : Theme.fieldBorder
            onClicked: choice.chosen(modelData.id)
        }
    }

    Text {
        Layout.fillWidth: true
        visible: choice.settings.length === 0
        text: qsTr("Nenhuma configuração ainda: o desenho padrão do Meu Hinário será usado. Crie configurações em meuhinario.com.br.")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }
}
