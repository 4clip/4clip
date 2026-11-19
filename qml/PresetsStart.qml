pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Coluna "Começar" da tela de presets: preset vazio, abrir arquivo e modelos.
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

            SectionLabel { label: qsTr("Começar") }

            StartButton {
                id: newEmpty
                title: qsTr("Novo preset vazio")
                caption: qsTr("1080p30, sem inputs")
                onClicked: column.templateChosen("empty")
            }
            StartButton {
                title: qsTr("Abrir arquivo…")
                caption: qsTr("Arquivo .take de outro computador ou pendrive")
                onClicked: column.openFileRequested()
            }

            SectionLabel { label: qsTr("Novo a partir de modelo"); Layout.topMargin: 12 }

            Repeater {
                model: App.presets.templates.filter(model => model.key !== "empty")

                StartButton {
                    required property var modelData
                    title: modelData.name
                    caption: modelData.description
                    tags: modelData.tags
                    onClicked: column.templateChosen(modelData.key)
                }
            }

            // Link discreto para quem ainda não conhece o Take; em destaque até o tour ser feito.
            TButton {
                Layout.topMargin: 12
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
        }
    }

    component SectionLabel: Text {
        property string label
        text: label.toUpperCase()
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 11
        font.weight: Font.Bold
        font.letterSpacing: 1.2
    }

    component StartButton: Rectangle {
        id: button

        property string title
        property string caption
        property var tags: []
        signal clicked

        Layout.fillWidth: true
        implicitHeight: Math.max(52, info.implicitHeight + 20)
        radius: Theme.radiusControl
        color: hover.hovered ? Theme.button : Theme.card
        border.color: Theme.cardBorder
        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: title

        Keys.onReturnPressed: clicked()
        Keys.onSpacePressed: clicked()

        ColumnLayout {
            id: info
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            anchors.margins: 12
            spacing: 4

            Text {
                text: button.title
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }
            Text {
                Layout.fillWidth: true
                text: button.caption
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
            Text {
                Layout.fillWidth: true
                visible: button.tags.length > 0
                text: button.tags.join(" · ")
                color: Theme.accentText
                font.family: Theme.sans
                font.pixelSize: 11
                wrapMode: Text.WordWrap
            }
        }

        HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: button.clicked() }
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: "transparent"
            border.color: Theme.accentText
            border.width: 2
            visible: button.activeFocus
        }
    }
}
