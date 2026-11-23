pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import TakeUi
import TakeBiblia

// "Adicionar input › Bíblia" (mockup AddBible): busca, passagem, versículos, exibição e a fila
// do evento. Grava em settings.state: `style`, `firstPassage` (com `verse`, o versículo da prévia)
// e `queueAdd` (passagens que entram na fila ao adicionar). Não muda a leitura nem a fila do
// preset (o plugin aplica isso uma vez, quando o input é criado). Sem versão baixada, só a lista
// de versões para baixar.
ColumnLayout {
    id: root

    required property InputDraftState form
    required property int inputId
    required property var controller
    readonly property var versions: controller.versions
    readonly property var values: form.setting("state", {})
    readonly property bool hasVersion: versions.installedCount > 0
    // A do primeiro versículo já escolhido (se ainda baixada); senão a primeira baixada.
    readonly property string initialVersion: {
        const installed = root.versions.installed
        const chosen = (root.values.firstPassage || {}).version || ""
        if (installed.some(v => v.id === chosen))
            return chosen
        return installed.length > 0 ? installed[0].id : ""
    }

    spacing: 20

    function setState(key, value) {
        const copy = Object.assign({}, root.form.setting("state", {}))
        if (JSON.stringify(copy[key]) === JSON.stringify(value))
            return
        copy[key] = value
        form.setSetting("state", copy)
    }

    function abbreviationOf(versionId) {
        const found = root.versions.installed.find(v => v.id === versionId)
        return found ? found.abbreviation : versionId
    }

    function addToQueue() {
        const passage = passagePicker.passage()
        if (!passage.book)
            return
        delete passage.verse
        const pending = (root.values.queueAdd || []).slice()
        const same = p => p.version === passage.version && p.book === passage.book && p.chapter === passage.chapter
                          && p.start === passage.start && p.end === passage.end
        if (pending.some(same))
            return
        passage.label = qsTr("%1 · %2").arg(passagePicker.reference).arg(root.abbreviationOf(passage.version))
        pending.push(passage)
        root.setState("queueAdd", pending)
    }

    function removePending(index) {
        const pending = (root.values.queueAdd || []).slice()
        pending.splice(index, 1)
        root.setState("queueAdd", pending)
    }

    BiblePicker {
        id: passagePicker
        library: root.controller.library
        versionId: root.initialVersion
        onChanged: root.setState("firstPassage", passagePicker.valid ? passagePicker.passage() : ({}))
    }
    VerseFinder {
        id: verseFinder
        library: root.controller.library
        versionId: passagePicker.versionId
    }

    FormSection {
        Layout.fillWidth: true
        visible: !root.hasVersion
        title: qsTr("Bíblia")

        Text {
            Layout.fillWidth: true
            text: qsTr("Baixe uma versão da Bíblia para usar sem internet.")
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }
        VersionDownloadsCard {
            Layout.fillWidth: true
            versions: root.versions
        }
    }

    ReferenceSearch {
        Layout.fillWidth: true
        visible: root.hasVersion
        picker: passagePicker
        finder: verseFinder
    }

    FormSection {
        Layout.fillWidth: true
        visible: root.hasVersion
        title: qsTr("Passagem")

        PassagePicker {
            Layout.fillWidth: true
            picker: passagePicker
            versions: root.versions
        }
        VerseList {
            Layout.fillWidth: true
            Layout.preferredHeight: 280
            model: passagePicker.verses
            badge: qsTr("NO PREVIEW")
            onPicked: number => passagePicker.pickVerse(number)
        }
    }

    DisplayOptions {
        Layout.fillWidth: true
        visible: root.hasVersion
        style: root.values.style || ({})
        onEdited: updated => root.setState("style", updated)
    }

    ReadingQueue {
        Layout.fillWidth: true
        visible: root.hasVersion
        hub: root.controller.hub
        pending: root.values.queueAdd || []
        addLabel: passagePicker.valid ? passagePicker.compactReference : ""
        onAddClicked: root.addToQueue()
        onPendingRemoved: index => root.removePending(index)
    }
}
