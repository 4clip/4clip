import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// "Sobre o Airo": marca, versão e motor em uso. Abre pelo nome do app na barra superior.
Popup {
    id: dialog

    modal: true
    dim: true
    padding: 28
    width: Math.min(380, (parent ? parent.width : 380) - 48)
    anchors.centerIn: Overlay.overlay
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    onOpened: closeButton.forceActiveFocus()

    ModalTracker { watched: dialog }
    Overlay.modal: Rectangle { color: Theme.scrim }

    background: Rectangle {
        radius: Theme.radiusWindow
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    component Line: Text {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignHCenter
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 13
        wrapMode: Text.WordWrap
    }

    contentItem: ColumnLayout {
        spacing: 6

        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 84
            Layout.preferredHeight: 84
            Layout.bottomMargin: 10
            radius: Theme.radiusWindow * 1.5
            color: Theme.window
            border.color: Theme.cardBorder

            BrandMark {
                anchors.centerIn: parent
                markHeight: 44
            }
        }

        Text {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: "Airo"
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 24
            font.weight: Font.Bold
        }
        Line {
            text: qsTr("Versão %1").arg(Qt.application.version)
            font.family: Theme.mono
            font.pixelSize: 12
        }
        Line {
            Layout.topMargin: 8
            text: qsTr("Switcher de vídeo ao vivo para igrejas.")
            color: Theme.text
        }
        Line {
            text: qsTr("Motor de vídeo: %1").arg(App.engineName)
        }
        // Marca de terceiro: o nome não passa pelo qsTr, só a frase. O runtime do NDI não vai
        // no pacote (o usuário instala), então não há licença dele nos avisos de terceiros.
        Line {
            readonly property string ndiMark: "NDI®"
            readonly property string ndiSite: "https://ndi.video/"
            Layout.topMargin: 8
            text: qsTr("%1 é marca registrada da Vizrt NDI AB. %2").arg(ndiMark).arg(ndiSite)
            font.pixelSize: 11
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 16
            spacing: 8

            // Abre o THIRD-PARTY-NOTICES.txt do pacote no app padrão do sistema. Sem o arquivo
            // (build fora do macOS, que ainda não monta os avisos), fica desligado.
            TButton {
                implicitHeight: 40
                text: qsTr("Licenças de terceiros")
                enabled: ThirdPartyNotices.available
                onClicked: Qt.openUrlExternally(ThirdPartyNotices.url)
            }
            TButton {
                id: closeButton
                implicitHeight: 40
                text: qsTr("Fechar")
                onClicked: dialog.close()
                Keys.onReturnPressed: dialog.close()
            }
        }
    }
}
