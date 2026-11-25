import QtQuick
import QtQuick.Controls.Basic

// Link fourclip://open?preset=<nome> (App.presetLink decide o que abrir): a janela vem para frente;
// a tela de presets aparece quando o link não tem preset para abrir e some quando ele abriu um.
Item {
    id: link

    required property Window appWindow
    required property Popup presetsScreen

    visible: false

    Connections {
        target: App.presetLink

        function onActivationRequested() {
            if (link.appWindow.visibility === Window.Minimized)
                link.appWindow.showNormal()
            link.appWindow.raise()
            link.appWindow.requestActivate()
        }
        function onPresetsRequested() { link.presetsScreen.open() }
        function onPresetOpened() { link.presetsScreen.close() }
    }
}
