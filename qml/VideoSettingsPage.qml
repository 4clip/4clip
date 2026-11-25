pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Configurações › Vídeo e saída (mockup SettingsGeneral, seções "Vídeo do projeto" e
// "Processamento", com impacto e teste de desempenho embaixo): quatro formatos prontos, a taxa
// de quadros exata e a cor (espaço e faixa). Trocar refaz as fontes no motor (a imagem pisca por um instante), por isso
// fica travado enquanto algo está no ar (App.videoSettings.locked).
ColumnLayout {
    id: page

    readonly property var video: App.videoSettings
    readonly property var format: video.format

    // Taxas exatas de cada família: a das câmeras no Brasil (29,97), a redonda e a PAL.
    readonly property var rates30: [29.97, 30, 25]
    readonly property var rates60: [59.94, 60, 50]
    readonly property bool is60: format.fps >= 48
    readonly property var familyRates: is60 ? rates60 : rates30

    readonly property var presets: [
        { width: 1920, height: 1080, high: false, label: qsTr("1080p30"), sub: qsTr("Full HD · 30 fps"),
          hint: qsTr("Ideal para transmissões e YouTube"), standard: true },
        { width: 1920, height: 1080, high: true, label: qsTr("1080p60"), sub: qsTr("Full HD · 60 fps"),
          hint: qsTr("Movimentos mais suaves"), standard: false },
        { width: 1280, height: 720, high: false, label: qsTr("720p30"), sub: qsTr("HD · 30 fps"),
          hint: qsTr("Computadores mais simples"), standard: false },
        { width: 3840, height: 2160, high: false, label: qsTr("4K 30"), sub: qsTr("Ultra HD · 30 fps"),
          hint: qsTr("Exige GPU forte e disco rápido"), standard: false }
    ]

    function sameRate(a, b) {
        return Math.abs(a - b) < 0.001
    }

    function rateIndex(rates, fps) {
        return rates.findIndex(rate => page.sameRate(rate, fps))
    }

    function isCurrent(preset) {
        return preset.height === format.height && preset.high === is60
    }

    // Leva a taxa exata para a família do formato escolhido (29,97 vira 59,94, 25 vira 50).
    function pick(preset) {
        const target = preset.high ? rates60 : rates30
        const position = rateIndex(familyRates, format.fps)
        video.setResolution(preset.width, preset.height)
        video.setFrameRate(target[position >= 0 ? position : 1])
    }

    function rateName(fps) {
        const number = Number(fps).toLocaleString(Qt.locale(), "f", fps % 1 === 0 ? 0 : 2)
        return sameRate(fps, 29.97) || sameRate(fps, 59.94) ? qsTr("%1 fps (câmeras comuns no Brasil)").arg(number)
                                                            : qsTr("%1 fps").arg(number)
    }

    spacing: 16

    SettingsPageHeader {
        Layout.fillWidth: true
        title: qsTr("Vídeo e saída")
        description: qsTr("Formato do program: vale para a transmissão, a gravação e o telão. Fica guardado no preset.")
    }

    Text {
        Layout.fillWidth: true
        visible: page.video.locked
        text: qsTr("Pare a gravação, a transmissão, o MultiCorder, o telão e as saídas externas para trocar o formato.")
        color: Theme.warning
        font.family: Theme.sans
        font.pixelSize: 13
        wrapMode: Text.WordWrap
    }

    SettingsCard {
        Layout.fillWidth: true
        title: qsTr("Vídeo do projeto")
        description: qsTr("Resolução e quadros por segundo do program, da gravação e da transmissão.")
        enabled: !page.video.locked
        opacity: enabled ? 1 : 0.45

        GridLayout {
            Layout.fillWidth: true
            columns: 4
            columnSpacing: 8
            Accessible.role: Accessible.Grouping
            Accessible.name: qsTr("Formato do projeto")

            Repeater {
                model: page.presets
                FormatChoice {
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: 1
                    preset: modelData
                    chosen: page.isCurrent(modelData)
                    onClicked: page.pick(modelData)
                }
            }
        }

        WarningNote {
            Layout.fillWidth: true
            visible: App.replay.active
            text: qsTr("O replay está ligado: trocar o formato ou a cor recomeça o replay, e o trecho já guardado se perde.")
        }

        WarningNote {
            Layout.fillWidth: true
            visible: page.format.height === 2160
            text: qsTr("4K quadruplica o trabalho da GPU e o espaço em disco. O YouTube aceita, mas a maioria das igrejas não tem internet para transmitir em 4K.")
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            FormField {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                label: qsTr("Taxa de quadros exata")
                status: qsTr("Use a mesma das suas câmeras.")

                TComboBox {
                    id: rateBox
                    Layout.fillWidth: true
                    model: page.familyRates.map(rate => ({ id: rate, name: page.rateName(rate) }))
                    currentIndex: page.rateIndex(page.familyRates, page.format.fps)
                    // Preset antigo com taxa fora da família (24 fps): mostra a taxa assim mesmo.
                    displayText: currentIndex >= 0 ? currentText : page.rateName(page.format.fps)
                    Accessible.name: qsTr("Taxa de quadros exata")
                    onActivated: index => page.video.setFrameRate(rateBox.valueAt(index))
                }
            }

            // Trocar a cor refaz o vídeo como o formato (travado no ar): as fontes continuam, mas o
            // replay ligado recomeça (aviso acima).
            VideoColorField {
                label: qsTr("Espaço de cor")
                status: qsTr("Na dúvida, deixe Rec. 709.")
                // Rec. 2100 (HDR) pede vídeo de 10 bits (P010) e encoders HEVC de 10 bits na libobs;
                // o program do 4clip é NV12 (8 bits), então fica apagado.
                choices: [
                    { id: "rec709", name: qsTr("Rec. 709 (padrão HD)") },
                    { id: "rec601", name: qsTr("Rec. 601 (vídeo antigo SD)") },
                    { id: "rec2100pq", name: qsTr("Rec. 2100 PQ (HDR)"), enabled: false }
                ]
                current: page.format.colorSpace
                onChosen: value => page.video.setColorSpace(value)
            }

            VideoColorField {
                label: qsTr("Faixa de cor")
                // A faixa só vale na conversão para os encoders: o telão, o preview e o program
                // do 4clip desenham o vídeo em RGB e não mudam.
                status: qsTr("Vale para a gravação e a transmissão; o telão não muda.")
                choices: [
                    { id: "limited", name: qsTr("Limitada (TV e YouTube)") },
                    { id: "full", name: qsTr("Completa (0–255, edição no computador)") }
                ]
                current: page.format.colorRange
                onChosen: value => page.video.setColorRange(value)
            }
        }
    }

    VideoProcessingCard {
        Layout.fillWidth: true
    }

    // No mockup (diálogo de 1280 px) estes cartões ficam numa coluna ao lado; aqui o diálogo tem
    // até 1120 px e o formato precisa da largura toda, então eles vêm embaixo, lado a lado.
    VideoPerformancePanel {
        Layout.fillWidth: true
    }

    // Cartão de um formato pronto: nome, selo PADRÃO, resolução e para que serve.
    component FormatChoice: AbstractButton {
        id: choice

        property var preset
        property bool chosen: false

        implicitHeight: Math.max(84, body.implicitHeight + 24)
        padding: 12
        focusPolicy: Qt.TabFocus
        hoverEnabled: true
        checkable: false
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("%1, %2").arg(preset.label).arg(preset.sub)
        Accessible.checked: chosen

        background: Rectangle {
            radius: Theme.radiusControl
            color: choice.chosen ? Theme.selected : Theme.panel
            border.width: choice.visualFocus ? 2 : 1
            border.color: choice.chosen || choice.visualFocus ? Theme.accent : Theme.fieldBorder

            Rectangle {
                anchors.fill: parent
                radius: parent.radius
                color: Theme.hoverTint
                opacity: choice.down ? 0.10 : (choice.hovered && choice.enabled ? 0.04 : 0.0)
            }
        }

        contentItem: ColumnLayout {
            id: body
            spacing: 4

            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                Text {
                    text: choice.preset.label
                    color: Theme.text
                    font.family: Theme.mono
                    font.pixelSize: 15
                    font.weight: Font.DemiBold
                }
                Item { Layout.fillWidth: true }
                Rectangle {
                    visible: choice.preset.standard
                    implicitWidth: badge.implicitWidth + 12
                    implicitHeight: 18
                    radius: 4
                    color: Theme.previewLabel
                    Text {
                        id: badge
                        anchors.centerIn: parent
                        text: qsTr("PADRÃO")
                        color: Theme.textOnPrimary
                        font.family: Theme.sans
                        font.pixelSize: 10
                        font.weight: Font.Bold
                    }
                }
            }
            Text {
                Layout.fillWidth: true
                text: choice.preset.sub
                color: Theme.textButton
                font.family: Theme.sans
                font.pixelSize: 12
                elide: Text.ElideRight
            }
            Text {
                Layout.fillWidth: true
                text: choice.preset.hint
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 11
                wrapMode: Text.WordWrap
            }
            Item { Layout.fillHeight: true }
        }
    }
}
