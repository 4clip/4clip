pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import TakeUi

// Painel de propriedades de um input Bíblia (ao vivo): passagem atual, apresentar/parar, versículo
// anterior/próximo, os versículos da passagem (clique pula e mostra), a exibição deste input e o
// botão da janela Bíblia. Versão da leitura que não está neste computador: "Baixar agora".
ColumnLayout {
    id: root

    required property InputDraftState form
    required property int inputId
    required property var controller
    readonly property var hub: controller.hub
    readonly property var versions: controller.versions
    // Ler `revision` faz a vista ser recalculada a cada mudança da leitura.
    readonly property var view: hub.revision >= 0 ? hub.inputView(inputId) : ({})
    readonly property bool hasPassage: (view.reference || "").length > 0
    readonly property bool installed: versions.installed.some(v => v.id === view.version)
    readonly property bool missing: (view.version || "").length > 0 && !installed

    spacing: 20

    function run(action) {
        App.plugins.run(action, root.inputId)
    }

    // Os versículos da passagem num ListModel com os papéis do VerseList (todos na faixa).
    function refill() {
        verseModel.clear()
        for (const verse of (root.view.verses || []))
            verseModel.append({ number: verse.number, label: verse.label, text: verse.preview,
                                blank: verse.blank, inRange: true, current: verse.current })
    }
    onViewChanged: refill()
    Component.onCompleted: refill()

    ListModel { id: verseModel }

    BibleTabMissing {
        Layout.fillWidth: true
        visible: root.missing
        versions: root.versions
        versionId: root.view.version || ""
        abbreviation: root.view.abbreviation || ""
    }

    FormSection {
        Layout.fillWidth: true
        title: qsTr("Passagem atual")

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    Layout.fillWidth: true
                    text: root.hasPassage ? qsTr("%1 · %2").arg(root.view.reference).arg(root.view.abbreviation)
                                          : qsTr("Nenhuma passagem")
                    color: Theme.text
                    font.family: Theme.sans
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }
                Text {
                    text: !root.hasPassage ? qsTr("Abra a janela Bíblia para escolher")
                        : root.installed && !root.view.available ? qsTr("Carregando a Bíblia…")
                        : qsTr("Tela %1 de %2").arg(root.view.screen).arg(root.view.screens)
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 12
                }
            }
            TButton {
                implicitHeight: 36
                text: qsTr("Abrir Bíblia")
                onClicked: root.hub.windowOpen = true
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            TButton {
                implicitHeight: 36
                enabled: root.hasPassage
                text: qsTr("‹ Versículo anterior")
                onClicked: root.run("biblia.previous")
            }
            TButton {
                implicitHeight: 36
                enabled: root.hasPassage
                text: qsTr("Próximo ›")
                onClicked: root.run("biblia.next")
            }
            Item { Layout.fillWidth: true }
            TButton {
                implicitHeight: 36
                enabled: root.hasPassage
                text: root.view.visible ? qsTr("■ Parar") : qsTr("▶︎ Apresentar")
                ink: root.view.visible ? Theme.dangerText : Theme.success
                onClicked: root.run("biblia.toggle")
            }
        }
    }

    FormSection {
        Layout.fillWidth: true
        visible: verseModel.count > 0
        title: qsTr("Versículos · clique para pular")

        VerseList {
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(contentHeight, 320)
            model: verseModel
            badge: qsTr("ATUAL")
            onPicked: number => root.hub.jump(root.inputId, number)
        }
    }

    DisplayOptions {
        Layout.fillWidth: true
        style: root.view.style || ({})
        onEdited: updated => root.hub.setInputStyle(root.inputId, updated)
    }
}
