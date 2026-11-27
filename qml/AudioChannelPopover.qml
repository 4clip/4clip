pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Popover "Novo canal de áudio" / "Canal X" do mixer (mesmo padrão do ChannelBusesMenu: leve, o
// switcher continua à vista). No canal novo, o rascunho (aparelho, nome, envio) fica aqui até
// "Adicionar canal"; na edição, cada mudança vale na hora. A escuta dos aparelhos só fica
// ligada enquanto ele está aberto. Regras (limite, mudo no ar, nomes) no AudioChannelsController.
Popup {
    id: popover

    // A faixa em edição (ChannelStrip); null no canal novo.
    property var strip: null
    readonly property bool isNew: strip === null
    property string draftDevice: ""
    property int draftInputs: 2
    property string draftName: ""
    property bool nameEdited: false
    property int draftMixes: 1
    property bool manualPick: false
    property bool confirmingRemove: false
    property string pendingDevice: ""

    readonly property string device: isNew ? draftDevice : strip.device
    readonly property int mixes: isNew ? draftMixes : strip.mixes
    readonly property int row: isNew ? -1 : strip.index
    readonly property bool canAdd: draftDevice.length > 0 && App.audioChannels.canAdd && App.audioInputs.deviceCount > 0

    signal added(int row)
    signal removed

    width: 340
    height: Math.min(implicitHeight, 520) // com `margins`, o Popup encolhe se a janela for menor
    padding: 14
    margins: 8 // nunca sai da janela
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    ModalTracker { watched: popover }

    background: Rectangle {
        radius: Theme.radiusControl
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    function openNew(anchor) {
        place(anchor)
        strip = null
        draftDevice = ""
        draftName = ""
        nameEdited = false
        draftMixes = 1
        manualPick = false
        open()
    }

    // mode: "edit", "rename" (campo Nome focado) ou "remove" (já na confirmação).
    function openEdit(item, mode) {
        place(item)
        strip = item
        open()
        confirmingRemove = mode === "remove"
        if (mode === "rename") {
            body.nameField.input.forceActiveFocus()
            body.nameField.input.selectAll()
        }
    }

    function place(anchor) {
        parent = anchor
        x = -width - 8
        y = 0
    }

    function pick(deviceId) {
        if (isNew) {
            manualPick = true
            chooseDraft(deviceId)
        } else if (deviceId !== strip.device) {
            if (App.audioChannels.isAudibleOnAir(row))
                pendingDevice = deviceId
            else
                App.audioChannels.setDevice(row, deviceId)
        }
    }

    function chooseDraft(deviceId) {
        draftDevice = deviceId
        draftInputs = App.audioInputs.inputsOf(deviceId)
        if (!nameEdited)
            draftName = App.audioChannels.suggestedName(deviceId)
    }

    function chooseInitial() {
        const deviceId = App.audioInputs.initialDevice(App.audioChannelChecks.usedDevices())
        if (deviceId.length > 0)
            chooseDraft(deviceId)
    }

    function add() {
        if (!canAdd)
            return
        const newRow = App.audioChannels.add(draftDevice, draftName, draftMixes)
        close()
        added(newRow)
    }

    onOpened: {
        App.audioInputs.open(isNew ? "" : strip.device, isNew ? "" : strip.deviceName)
        if (isNew)
            chooseInitial()
    }
    onClosed: {
        App.audioInputs.close()
        pendingDevice = ""
        confirmingRemove = false
    }

    Connections {
        target: App.audioInputs
        // Depois da escuta, o canal novo passa para o aparelho que tem som (se o operador não escolheu).
        function onListened() {
            if (popover.opened && popover.isNew && !popover.manualPick)
                popover.chooseInitial()
        }
    }

    Shortcut {
        sequences: ["Return", "Enter"]
        enabled: popover.opened && popover.isNew
        onActivated: popover.add()
    }

    contentItem: ColumnLayout {
        spacing: 12

        AudioChannelPopoverHeader {
            Layout.fillWidth: true
            title: popover.isNew ? qsTr("Novo canal de áudio") : qsTr("Canal %1").arg(popover.strip.name)
            isNew: popover.isNew
            onCloseRequested: popover.close()
        }

        AudioChannelPopoverBody {
            id: body
            Layout.fillWidth: true
            Layout.fillHeight: true
            owner: popover
        }

        AudioChannelFooter {
            Layout.fillWidth: true
            isNew: popover.isNew
            confirmingRemove: popover.confirmingRemove
            canAdd: popover.canAdd
            blockedReason: !App.audioChannels.canAdd
                           ? qsTr("Limite de %n canais. Remova um canal para adicionar outro.", "", App.audioChannels.maxChannels)
                           : qsTr("Escolha de onde vem o som.")
            channelName: popover.isNew ? "" : popover.strip.name
            routedLetters: popover.routedLetters()
            onCancelRequested: popover.close()
            onAddRequested: popover.add()
            onRemoveRequested: popover.confirmingRemove = true
            onRemoveKept: popover.confirmingRemove = false
            onDoneRequested: popover.close()
            onRemoveConfirmed: {
                // Fecha antes: a faixa (pai do popover) some junto com o canal.
                const removedRow = popover.row
                popover.close()
                App.audioChannels.remove(removedRow)
                popover.removed()
            }
        }
    }

    // "M, A": para onde o canal vai hoje (M e os buses ativos).
    function routedLetters() {
        const choices = [{ letter: "M", mix: 0 }].concat(App.audioSettings.activeBuses)
        return choices.filter(choice => (mixes & (1 << choice.mix)) !== 0).map(choice => choice.letter).join(", ")
    }
}
