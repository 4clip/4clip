import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// "Sobre o 4clip" (design/mockup/About.dc.html): janela própria, não modal. Abre pelo menu do
// sistema (AppMenu) e pelo nome do app na barra superior; chamar de novo só traz à frente.
Window {
    id: aboutWindow

    readonly property int padding: 28
    readonly property int fixedWidth: 420
    // Tamanho fixo, do conteúdo (os limites não podem ler a própria altura: laço de binding).
    readonly property int fixedHeight: Math.ceil(content.implicitHeight) + 2 * padding

    function present() {
        show()
        raise()
        requestActivate()
    }

    title: qsTr("Sobre o 4clip")
    flags: Qt.Dialog
    modality: Qt.NonModal
    color: Theme.panel
    width: fixedWidth
    height: fixedHeight
    minimumWidth: fixedWidth
    maximumWidth: fixedWidth
    minimumHeight: fixedHeight
    maximumHeight: fixedHeight

    onVisibleChanged: if (visible) closeButton.forceActiveFocus()

    Shortcut {
        sequences: [StandardKey.Cancel]
        onActivated: aboutWindow.close()
    }

    component Line: Text {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignHCenter
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 13
        wrapMode: Text.WordWrap
    }

    ColumnLayout {
        id: content

        x: aboutWindow.padding
        y: aboutWindow.padding
        width: aboutWindow.fixedWidth - 2 * aboutWindow.padding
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
            text: "4clip"
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 24
            font.weight: Font.Bold
        }
        Line {
            text: AppMenu.build.length > 0 ? qsTr("Versão %1 · build %2").arg(AppMenu.version).arg(AppMenu.build)
                                           : qsTr("Versão %1").arg(AppMenu.version)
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

        // Site do 4clip: o endereço é dado, não texto traduzido.
        Text {
            id: site
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 8
            topPadding: 4
            bottomPadding: 4
            text: AppMenu.websiteLabel
            color: siteHover.hovered ? Theme.accentTextStrong : Theme.accentText
            font.family: Theme.sans
            font.pixelSize: 13
            font.underline: siteHover.hovered
            Accessible.role: Accessible.Link
            Accessible.name: qsTr("Site do 4clip")
            Accessible.onPressAction: AppMenu.openWebsite()

            HoverHandler { id: siteHover; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: AppMenu.openWebsite() }
        }

        // Crédito do Meu Hinário, plugin que vem com o 4clip. Nome e endereço são marca, fora do qsTr.
        Line {
            readonly property string hymnal: "Meu Hinário"
            readonly property string hymnalSite: "meuhinario.com.br"
            Layout.topMargin: 8
            text: qsTr("Hinos do %1 · %2").arg(hymnal).arg(hymnalSite)
            font.pixelSize: 12
        }
        // Marca de terceiro: o nome não passa pelo qsTr, só a frase. O runtime do NDI não vai
        // no pacote (o usuário instala), então não há licença dele nos avisos de terceiros.
        Line {
            readonly property string ndiMark: "NDI®"
            readonly property string ndiSite: "https://ndi.video/"
            text: qsTr("%1 é marca registrada da Vizrt NDI AB. %2").arg(ndiMark).arg(ndiSite)
            font.pixelSize: 11
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 16
            spacing: 8

            // Abre o THIRD-PARTY-NOTICES.txt do pacote no app padrão do sistema. Sem o arquivo
            // (build sem os avisos montados), fica desligado.
            TButton {
                implicitHeight: 40
                text: qsTr("Licenças de terceiros")
                enabled: AppMenu.noticesAvailable
                onClicked: AppMenu.openThirdPartyNotices()
            }
            TButton {
                id: closeButton
                implicitHeight: 40
                text: qsTr("Fechar")
                onClicked: aboutWindow.close()
                Keys.onReturnPressed: aboutWindow.close()
            }
        }
    }
}
