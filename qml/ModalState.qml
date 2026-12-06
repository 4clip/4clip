pragma Singleton
import QtQuick

// Quantos diálogos, painéis e popups estão abertos na janela principal.
// As superfícies de vídeo nativas (VideoSurface) ficam por cima de tudo o que o QML desenha,
// então se suspendem quando algo cai por cima delas e a miniatura aparece no lugar: todas com
// `videoSuspended` (diálogo modal que escurece a janela, véu do tour, menus da barra) e cada uma
// só se um dos `popupRects` cruza a área dela (menus, popovers, listas, o painel de propriedades).
// Todo Popup/Drawer da janela principal declara um ModalTracker. Com `active`, os atalhos do
// switcher também param (Main.qml).
QtObject {
    property int openCount: 0
    readonly property bool active: openCount > 0
    // O véu do tour cobre o vídeo sem ser diálogo: as superfícies se suspendem, mas os atalhos
    // (CUT, Quick Play) continuam valendo, já que o tour ensina a usá-los.
    property bool videoCovered: false
    // Menus da barra do Windows e do Linux (AppMenuBar) abertos. Eles caem por cima dos monitores:
    // sem suspender o vídeo nativo, o menu ficava por baixo do preview. Não contam como diálogo:
    // Configurações e Atalhos continuam valendo dentro do menu aberto.
    property int menusOpen: 0
    // Diálogos modais que escurecem a janela inteira (dim): o escuro passa por cima dos monitores.
    property int dimmedCount: 0
    readonly property bool videoSuspended: videoCovered || menusOpen > 0 || dimmedCount > 0
    // Retângulos, na janela, dos popups abertos que não escurecem a janela (VideoSurface.popupRects).
    property var popupRects: []

    property var covers: [] // {tracker, rect}, um por popup aberto

    function setPopupRect(tracker, rect) {
        const others = covers.filter(cover => cover.tracker !== tracker)
        covers = others.concat([{ tracker: tracker, rect: rect }])
        popupRects = covers.map(cover => cover.rect)
    }

    function clearPopupRect(tracker) {
        if (!covers.some(cover => cover.tracker === tracker))
            return
        covers = covers.filter(cover => cover.tracker !== tracker)
        popupRects = covers.map(cover => cover.rect)
    }
}
