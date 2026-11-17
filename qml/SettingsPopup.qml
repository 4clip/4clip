import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Ajustes rápidos (botão "Ajustes" do rodapé). Hoje só o idioma; na etapa 4 isto vira
// a tela Geral das Configurações (design/mockup/SettingsGeneral.dc.html).
Popup {
    id: popup

    ModalTracker { watched: popup }

    modal: true
    dim: true
    padding: 20
    width: 420
    anchors.centerIn: Overlay.overlay
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    Overlay.modal: Rectangle { color: "#99000000" }

    background: Rectangle {
        radius: Theme.radiusWindow
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    contentItem: ColumnLayout {
        spacing: 18

        RowLayout {
            Layout.fillWidth: true

            Text {
                Layout.fillWidth: true
                text: qsTr("Ajustes")
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 17
                font.weight: Font.DemiBold
            }
            TButton {
                implicitWidth: 36
                implicitHeight: 36
                leftPadding: 0
                rightPadding: 0
                text: "×"
                textSize: 18
                Accessible.name: qsTr("Fechar ajustes")
                onClicked: popup.close()
            }
        }

        FormField {
            Layout.fillWidth: true
            label: qsTr("Idioma")
            hint: App.language.available.length > 2
                  ? qsTr("A interface muda na hora, sem reiniciar.")
                  : qsTr("Outros idiomas aparecem aqui quando a tradução deles estiver pronta.")

            TComboBox {
                Layout.fillWidth: true
                model: App.language.available
                textRole: "name"
                valueRole: "code"
                // Depende de count: a lista chega depois do primeiro cálculo.
                currentIndex: count > 0 ? indexOfValue(App.language.current) : -1
                Accessible.name: qsTr("Idioma da interface")
                onActivated: App.language.setLanguage(currentValue)
            }
        }
    }
}
