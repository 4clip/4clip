pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

// Luma key da aba Imagem: tira o fundo preto (o que é mais escuro que o limite fica
// transparente), onde o chroma key não serve. O interruptor é o cabeçalho do cartão; os ajustes
// só aparecem ligado. Edita o submapa `image.luma` {enabled, threshold, smoothness} do rascunho
// `form` (ImageAdjust::toMap); o painel aplica ao vivo.
Rectangle {
    id: card

    property InputDraftState form

    readonly property var defaults: ({ enabled: false, threshold: 12, smoothness: 8 })
    readonly property var luma: form ? form.part("image", "luma", {}) : ({})
    readonly property bool on: value("enabled")

    function value(field) {
        return luma[field] !== undefined ? luma[field] : defaults[field]
    }

    function setValue(field, newValue) {
        const copy = Object.assign({}, luma)
        copy[field] = newValue
        form.setPart("image", "luma", copy)
    }

    Layout.fillWidth: true
    implicitHeight: column.implicitHeight
    radius: Theme.radiusCard
    color: Theme.card
    border.color: Theme.cardBorder

    ColumnLayout {
        id: column
        width: parent.width
        spacing: 0

        TSwitchRow {
            Layout.fillWidth: true
            color: "transparent"
            border.width: 0
            title: qsTr("Luma key")
            info: qsTr("Remove o fundo preto: a letra clara sobre preto entra por cima da câmera.")
            checked: card.on
            onToggled: checked => card.setValue("enabled", checked)
        }

        ColumnLayout {
            visible: card.on
            Layout.fillWidth: true
            Layout.leftMargin: 12
            Layout.rightMargin: 12
            Layout.bottomMargin: 12
            spacing: 12

            TSliderRow {
                label: qsTr("Limite do preto")
                info: qsTr("O que for mais escuro que isto some. Suba até o fundo sumir sem apagar a letra.")
                from: 0; to: 100; stepSize: 1
                value: card.value("threshold")
                display: qsTr("%1%").arg(Math.round(value))
                onMoved: value => card.setValue("threshold", Math.round(value))
            }
            TSliderRow {
                label: qsTr("Suavização da borda")
                from: 0; to: 50; stepSize: 1
                value: card.value("smoothness")
                display: qsTr("%1%").arg(Math.round(value))
                onMoved: value => card.setValue("smoothness", Math.round(value))
            }
        }
    }
}
