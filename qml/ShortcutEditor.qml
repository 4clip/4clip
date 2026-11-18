pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Criar ou editar um atalho: grava a tecla ou o pad MIDI, escolhe a função e o alvo. Quem valida e guarda
// é o App.shortcuts; aqui só se monta o pedido.
Rectangle {
    id: editor

    property string shortcutId: "" // vazio = atalho novo
    property string keys: ""
    property string action: "cut"
    property int number: 1
    property int input: -1
    property string transition: ""
    property bool presetScoped: false

    readonly property var actionInfo: App.shortcuts.actions.find(item => item.action === action) || ({})
    readonly property bool isOverlay: action === "overlayToggle"
    readonly property bool usesInput: action === "previewInput" || action === "cutInput"
                                      || action === "takeInput" || isOverlay
    readonly property string conflict: keys.length > 0 ? App.shortcuts.conflictFor(keys, shortcutId) : ""
    readonly property bool complete: keys.length > 0 && (!actionInfo.needsTransition || transition.length > 0)

    signal finished

    function edit(shortcut) {
        App.shortcuts.cancelRecording()
        shortcutId = shortcut ? shortcut.id : ""
        keys = shortcut ? shortcut.keys : ""
        action = shortcut ? shortcut.action : "cut"
        number = shortcut && shortcut.number > 0 ? shortcut.number : 1
        input = shortcut ? shortcut.input : -1
        transition = shortcut ? shortcut.transition : ""
        presetScoped = shortcut ? shortcut.presetScoped : false
        status.text = ""
        if (!shortcut)
            App.shortcuts.startRecording()
    }

    function save() {
        const fields = { keys: keys, action: action, number: actionInfo.needsNumber ? number : 0,
                         input: usesInput ? input : -1,
                         transition: transition, presetScoped: presetScoped || (usesInput && input >= 0) }
        const ok = shortcutId.length > 0 ? App.shortcuts.update(shortcutId, fields)
                                         : App.shortcuts.add(fields).length > 0
        if (ok)
            finished()
        else
            status.text = qsTr("Não deu para salvar: confira a tecla ou pad, a função e o alvo.")
    }

    implicitHeight: body.implicitHeight + 28
    radius: Theme.radiusCard
    color: Theme.card
    border.color: Theme.accent

    Connections {
        target: App.shortcuts
        function onRecordingChanged() {
            if (!App.shortcuts.recording && App.shortcuts.recordedKeys.length > 0)
                editor.keys = App.shortcuts.recordedKeys
        }
        // O atalho em edição sumiu (outro preset aberto, input apagado): fecha o editor.
        function onChanged() {
            if (editor.visible && editor.shortcutId.length > 0
                    && !App.shortcuts.shortcuts.some(item => item.id === editor.shortcutId))
                editor.finished()
        }
    }

    ColumnLayout {
        id: body
        anchors.fill: parent
        anchors.margins: 14
        spacing: 14

        FormField {
            Layout.fillWidth: true
            label: qsTr("Tecla ou pad")
            status: App.shortcuts.recording ? qsTr("Pressione a tecla ou combinação, ou toque um pad MIDI. Esc cancela.")
                  : editor.conflict.length > 0 ? qsTr("Essa entrada já faz “%1”. As duas ficam ligadas; a do preset vale primeiro.").arg(editor.conflict)
                  : ""
            statusIsWarning: !App.shortcuts.recording && editor.conflict.length > 0

            TButton {
                Layout.fillWidth: true
                alignLeft: true
                text: App.shortcuts.recording ? qsTr("Pressione uma tecla ou toque um pad…")
                    : editor.keys.length > 0 ? App.shortcuts.keysText(editor.keys) : qsTr("Gravar tecla ou pad")
                fill: App.shortcuts.recording ? Theme.selected : Theme.field
                stroke: App.shortcuts.recording ? Theme.accent : Theme.fieldBorder
                Accessible.description: qsTr("Clique e pressione a tecla do atalho ou toque um pad MIDI")
                onClicked: App.shortcuts.recording ? App.shortcuts.cancelRecording() : App.shortcuts.startRecording()
            }
        }

        FormField {
            Layout.fillWidth: true
            label: qsTr("Função")

            TComboBox {
                Layout.fillWidth: true
                model: App.shortcuts.actions.map(item => ({ id: item.action, name: item.label }))
                currentIndex: count > 0 ? indexOfValue(editor.action) : -1
                Accessible.name: qsTr("Função do atalho")
                onActivated: {
                    editor.action = currentValue
                    // Posição da grade (até 20) não é canal de overlay (1–4).
                    if (editor.isOverlay && editor.number > App.overlays.channelCount)
                        editor.number = 1
                }
            }
        }

        FormField {
            visible: editor.actionInfo.needsTransition === true
            Layout.fillWidth: true
            label: qsTr("Transição")

            TComboBox {
                Layout.fillWidth: true
                model: App.switcher.transitions.map(item => ({ id: item.name, name: item.name }))
                currentIndex: count > 0 ? indexOfValue(editor.transition) : -1
                displayText: currentIndex < 0 ? qsTr("Escolha uma transição") : currentText
                Accessible.name: qsTr("Transição do atalho")
                onActivated: editor.transition = currentValue
            }
        }

        FormField {
            visible: editor.isOverlay
            Layout.fillWidth: true
            label: qsTr("Canal de overlay")

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Repeater {
                    model: App.overlays.channelCount
                    TChoiceButton {
                        required property int index
                        Layout.fillWidth: true
                        text: String(index + 1)
                        chosen: editor.number === index + 1
                        Accessible.name: qsTr("Overlay %1").arg(index + 1)
                        onClicked: editor.number = index + 1
                    }
                }
            }
        }

        ShortcutTargetField {
            visible: editor.usesInput
            Layout.fillWidth: true
            overlay: editor.isOverlay
            number: editor.number
            input: editor.input
            onNumberPicked: value => editor.number = value
            onInputPicked: value => editor.input = value
        }

        TSwitchRow {
            Layout.fillWidth: true
            title: qsTr("Só neste preset")
            info: qsTr("Guardado no preset aberto. Sem isso, o atalho vale em qualquer preset deste computador. Atalho com input específico é sempre do preset.")
            checked: editor.presetScoped || (editor.usesInput && editor.input >= 0)
            enabled: !(editor.usesInput && editor.input >= 0)
            onToggled: on => editor.presetScoped = on
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                id: status
                Layout.fillWidth: true
                color: Theme.dangerText
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
            TButton {
                text: qsTr("Cancelar")
                onClicked: {
                    App.shortcuts.cancelRecording()
                    editor.finished()
                }
            }
            TButton {
                enabled: editor.complete && !App.shortcuts.recording
                text: editor.shortcutId.length > 0 ? qsTr("Salvar") : qsTr("Adicionar")
                fill: Theme.primary
                stroke: Theme.primary
                onClicked: editor.save()
            }
        }
    }
}
