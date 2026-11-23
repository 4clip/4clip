pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Formulário das configurações de um input, escolhido pelo tipo. Usado no diálogo de
// adicionar e no painel de propriedades, com o mesmo InputDraftState.
ColumnLayout {
    id: root

    property InputDraftState form
    readonly property var info: kindInfo(form.kind)
    // O controle principal da fonte do formulário aberto (FormSection.sourceField), para o tour.
    readonly property Item sourceField: (formLoader.item as FormSection)?.sourceField ?? null

    spacing: 20

    function kindInfo(kind) {
        if (kind === InputKind.Plugin)
            return pluginInfo()
        const kinds = App.inputLibrary.kinds
        for (let i = 0; i < kinds.length; ++i) {
            if (kinds[i].kind === kind)
                return kinds[i]
        }
        return { available: false, reason: "" }
    }

    // Tipo de plugin do rascunho: {name, available} para o título do diálogo.
    function pluginInfo() {
        const settings = form.draft.settings || {}
        const types = App.plugins.inputTypes
        for (let i = 0; i < types.length; ++i) {
            if (types[i].plugin === settings.plugin && types[i].typeId === settings.type)
                return { name: types[i].name, available: true, reason: "" }
        }
        return { name: qsTr("Plugin"), available: false, reason: qsTr("O plugin deste input está desativado. Ative em Configurações › Plugins.") }
    }

    Loader {
        id: formLoader
        Layout.fillWidth: true
        // Recria o formulário ao trocar de tipo, para cada um começar do próprio padrão.
        sourceComponent: !root.info.available ? unavailable
                       : root.form.kind === InputKind.Plugin ? pluginForm
                       : (root.form.kind === InputKind.Camera || root.form.kind === InputKind.Screen) ? device
                       : (root.form.kind === InputKind.Image || root.form.kind === InputKind.Video) ? media
                       : root.form.kind === InputKind.List ? playlist
                       : root.form.kind === InputKind.Slides ? slides
                       : root.form.kind === InputKind.Stream ? stream
                       : root.form.kind === InputKind.Network ? ndi
                       : root.form.kind === InputKind.Browser ? browser
                       : slide
    }

    Component {
        id: device
        DeviceForm { form: root.form; kind: root.form.kind }
    }

    Component {
        id: media
        MediaFileForm { form: root.form; kind: root.form.kind }
    }

    Component {
        id: stream
        StreamForm { form: root.form }
    }

    Component {
        id: ndi
        NdiForm { form: root.form }
    }

    Component {
        id: browser
        BrowserForm { form: root.form }
    }

    Component {
        id: pluginForm
        PluginInputForm { form: root.form }
    }

    Component {
        id: playlist
        PlaylistForm { form: root.form }
    }

    Component {
        id: slides
        SlidesForm { form: root.form }
    }

    Component {
        id: slide
        SlideForm { form: root.form }
    }

    Component {
        id: unavailable
        Rectangle {
            implicitHeight: reason.implicitHeight + 32
            radius: Theme.radiusCard
            color: Theme.card
            border.color: Theme.cardBorder

            Text {
                id: reason
                anchors.fill: parent
                anchors.margins: 16
                text: qsTr("Este tipo não está disponível neste computador.") + "\n" + root.info.reason
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
        }
    }
}
