pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// "Largura de banda" do input NDI (AddNetwork.dc.html, aba NDI): alta para o program, baixa (a
// prévia reduzida que a fonte manda) para multiview ou Wi-Fi. Fica em settings.bandwidth
// ("high" | "low"; ver NdiSource).
FormSection {
    id: root

    property InputDraftState form

    title: qsTr("Largura de banda")

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        Repeater {
            model: [
                { id: "high", name: qsTr("Alta · qualidade total"), hint: qsTr("Para o program. Usa cerca de 130 Mb/s por câmera") },
                { id: "low", name: qsTr("Baixa · só prévia"), hint: qsTr("Economiza a rede. Use em multiview ou Wi-Fi") }
            ]

            delegate: TChoiceButton {
                required property var modelData

                // Colunas iguais e texto à esquerda, quebrando a explicação (como no mockup).
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                implicitHeight: 58
                alignLeft: true
                subtitleLines: 2
                text: modelData.name
                subtitle: modelData.hint
                chosen: root.form.setting("bandwidth", "high") === modelData.id
                onClicked: root.form.setSetting("bandwidth", modelData.id)
            }
        }
    }
}
