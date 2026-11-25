import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Coluna "Começar" da tela de presets: preset vazio, abrir arquivo e modelos por tipo de evento.
Rectangle {
    id: column

    signal openFileRequested
    signal templateChosen(string key)
    // "Fazer o tour": o tour do primeiro evento num preset de treino.
    signal tourRequested

    // Foco (com o contorno) em "Novo preset vazio": fim do tour, "Criar meu evento".
    function focusNew() {
        newEmpty.forceActiveFocus(Qt.TabFocusReason)
    }

    color: Theme.panel

    Flickable {
        anchors.fill: parent
        contentHeight: content.implicitHeight + 48
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}

        ColumnLayout {
            id: content
            x: 20
            y: 24
            width: parent.width - 40
            spacing: 12

            PresetSectionLabel { label: qsTr("Começar") }

            PresetStartButton {
                id: newEmpty
                title: qsTr("Novo preset vazio")
                caption: qsTr("1080p30, sem inputs")
                onClicked: column.templateChosen("empty")
            }
            PresetStartButton {
                title: qsTr("Abrir arquivo…")
                caption: qsTr("Arquivo .4clip de outro computador ou pendrive")
                onClicked: column.openFileRequested()
            }
            // Link discreto para quem ainda não conhece o 4clip; em destaque até o tour ser feito.
            // Fica logo abaixo de "Abrir arquivo…", para caber sem rolar na janela de 1440x900.
            TButton {
                implicitHeight: 36
                leftPadding: 0
                textSize: 12
                text: qsTr("Fazer o tour")
                Accessible.name: qsTr("Fazer o tour do primeiro evento")
                fill: "transparent"
                stroke: "transparent"
                ink: App.onboarding.tourCompleted ? Theme.textSecondary : Theme.accentText
                onClicked: column.tourRequested()
            }

            // Os modelos já vêm do C++ na ordem da tela; aqui só se separam por seção.
            PresetTemplateSection {
                Layout.topMargin: 12
                label: qsTr("Por tipo de evento")
                templates: App.presets.templates.filter(model => model.section === "event")
                onChosen: key => column.templateChosen(key)
            }
            PresetTemplateSection {
                Layout.topMargin: 12
                label: qsTr("Outros modelos")
                templates: App.presets.templates.filter(model => model.section === "basic" || model.section === "example")
                onChosen: key => column.templateChosen(key)
            }
        }
    }
}
