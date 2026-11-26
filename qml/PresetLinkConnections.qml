import QtQuick
import QtQuick.Controls.Basic

// Link fourclip://open?preset=<nome> (App.presetLink decide o que abrir): a janela vem para frente;
// a tela de presets aparece quando o link não tem preset para abrir e some quando ele abriu um.
// O link fourclip://signin da conta (App.license) também traz a janela para frente.
Item {
    id: link

    required property Window appWindow
    required property Popup presetsScreen

    visible: false

    function activate() {
        if (link.appWindow.visibility === Window.Minimized)
            link.appWindow.showNormal()
        link.appWindow.raise()
        link.appWindow.requestActivate()
    }

    Connections {
        target: App.license

        function onActivationRequested() { link.activate() }
    }

    Connections {
        target: App.presetLink

        function onActivationRequested() { link.activate() }
        function onPresetsRequested() { link.presetsScreen.open() }
        function onPresetOpened() { link.presetsScreen.close() }
    }
}
