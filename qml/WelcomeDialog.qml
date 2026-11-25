pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Boas-vindas (design/mockup/Onboarding): cinco slides com ilustração e texto. Setas trocam de
// slide, Esc fecha e "Pular apresentação" vai ao último slide (onde se escolhe entre explorar e o
// tour). Fechar marca as boas-vindas como vistas (App.onboarding); "Começar o tour"
// pede o tour ao App.tour. Quem decide quando aparecer é o App.onboarding.
Popup {
    id: dialog

    property int slide: 0
    // Aberta ao iniciar o 4clip: ao fechar sem tour, a tela de presets aparece como sempre.
    property bool atStartup: false
    property bool tourRequested: false
    readonly property WelcomeSlideTexts texts: WelcomeSlideTexts {}
    readonly property int count: texts.slides.length

    // Fechou sem começar o tour (pular, Esc, explorar sozinho, ou o tour recusou).
    signal dismissed

    function openAt(index) {
        atStartup = false
        go(index)
        open()
    }

    function openAtStartup() {
        openAt(0)
        atStartup = true
    }

    function go(index) {
        slide = Math.max(0, Math.min(index, count - 1))
    }

    function skipToLast() {
        go(count - 1)
        footer.focusMain()
    }

    // Um botão que some com o foco (Voltar no slide 1, Explorar sozinho ao sair do último) deixa
    // o foco fora do conteúdo e as setas param; devolve o foco ao botão principal.
    function keepFocusInside() {
        if (opened && !contentItem.activeFocus)
            footer.focusMain()
    }

    onSlideChanged: Qt.callLater(keepFocusInside)

    function startTour() {
        tourRequested = true
        close()
    }

    modal: true
    dim: true
    padding: 0
    focus: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(1120, (parent ? parent.width : 1120) - 48)
    height: Math.min(760, (parent ? parent.height : 760) - 48)
    closePolicy: Popup.CloseOnEscape

    onOpened: footer.focusMain()
    onClosed: {
        App.onboarding.markWelcomeSeen()
        const wantsTour = tourRequested
        tourRequested = false
        if (!(wantsTour && App.tour.start()))
            dismissed()
    }

    ModalTracker { watched: dialog }
    Overlay.modal: Rectangle { color: Theme.scrimStrong }

    background: Rectangle {
        radius: Theme.radiusWindow
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    contentItem: ColumnLayout {
        spacing: 0
        focus: true
        Accessible.role: Accessible.Dialog
        Accessible.name: qsTr("Boas-vindas ao 4clip")
        Keys.onLeftPressed: dialog.go(dialog.slide - 1)
        Keys.onRightPressed: dialog.go(dialog.slide + 1)

        WelcomeHeader {
            Layout.fillWidth: true
            counter: qsTr("%1 de %2").arg(dialog.slide + 1).arg(dialog.count)
            onSkipRequested: dialog.skipToLast()
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorder }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            WelcomeArt {
                Layout.preferredWidth: Math.min(620, dialog.width * 0.55)
                Layout.fillHeight: true
                slide: dialog.slide
            }

            Rectangle { Layout.preferredWidth: 1; Layout.fillHeight: true; color: Theme.panelBorder }

            WelcomeSlideText {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.leftMargin: 44
                Layout.rightMargin: 44
                Layout.topMargin: 48
                Layout.bottomMargin: 32
                slide: dialog.texts.slides[dialog.slide]
                last: dialog.slide === dialog.count - 1
            }
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorder }

        WelcomeFooter {
            id: footer
            Layout.fillWidth: true
            slide: dialog.slide
            titles: dialog.texts.slides.map(entry => entry.title)
            onGoTo: index => dialog.go(index)
            onExploreRequested: dialog.close()
            onTourRequested: dialog.startTour()
        }
    }
}
