pragma Singleton
import QtQuick

// Quantos diálogos, painéis e popups estão abertos na janela principal.
// As superfícies de vídeo nativas (VideoSurface) ficam por cima de tudo o que o QML desenha,
// então se suspendem enquanto `videoSuspended` for true e a miniatura aparece no lugar.
// Todo Popup/Drawer da janela principal declara um ModalTracker. Com `active`, os atalhos do
// switcher também param (Main.qml).
QtObject {
    property int openCount: 0
    readonly property bool active: openCount > 0
    // O véu do tour cobre o vídeo sem ser diálogo: as superfícies se suspendem, mas os atalhos
    // (CUT, Quick Play) continuam valendo, já que o tour ensina a usá-los.
    property bool videoCovered: false
    readonly property bool videoSuspended: active || videoCovered
}
