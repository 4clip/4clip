pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Formulário das configurações de um input, escolhido pelo tipo. Usado no diálogo de
// adicionar e no painel de propriedades, com o mesmo InputDraftState.
ColumnLayout {
    id: root

    property InputDraftState form
    readonly property var info: kindInfo(form.kind)

    spacing: 20

    function kindInfo(kind) {
        const kinds = App.inputLibrary.kinds
        for (let i = 0; i < kinds.length; ++i) {
            if (kinds[i].kind === kind)
                return kinds[i]
        }
        return { available: false, reason: "" }
    }

    Loader {
        Layout.fillWidth: true
        // Recria o formulário ao trocar de tipo, para cada um começar do próprio padrão.
        sourceComponent: !root.info.available ? unavailable
                       : (root.form.kind === InputKind.Camera || root.form.kind === InputKind.Screen) ? device
                       : (root.form.kind === InputKind.Image || root.form.kind === InputKind.Video) ? media
                       : root.form.kind === InputKind.List ? playlist
                       : root.form.kind === InputKind.Slides ? slides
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
        id: playlist
        PlaylistForm { form: root.form }
    }

    Component {
        id: slides
        SlidesForm { form: root.form }
    }

    Component {
        id: slide
        SlideForm { form: root.form; kind: root.form.kind }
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
                text: qsTr("Este tipo ainda não está disponível.") + "\n" + root.info.reason
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
        }
    }
}
