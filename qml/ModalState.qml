pragma Singleton
import QtQuick

// Quantos diálogos, painéis e popups estão abertos na janela principal.
// As superfícies de vídeo nativas (VideoSurface) ficam por cima de tudo o que o QML desenha,
// então se suspendem enquanto `active` for true e a miniatura aparece no lugar.
// Todo Popup/Drawer da janela principal declara um ModalTracker.
QtObject {
    property int openCount: 0
    readonly property bool active: openCount > 0
}
