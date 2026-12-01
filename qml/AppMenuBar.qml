pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic

// Barra de menus da janela no Windows e no Linux (design/mockup/About.dc.html): Arquivo com
// Configurações e Sair, Ajuda com Atalhos, Site, Licenças e Sobre. Desenhada nas cores do tema;
// no macOS quem faz este papel é MacMenuBar, na barra do sistema.
MenuBar {
    id: bar

    component BarMenu: Menu {
        id: barMenu
        topPadding: 5
        bottomPadding: 5
        implicitWidth: 240
        background: Rectangle {
            radius: Theme.radiusControl
            color: Theme.panel
            border.color: Theme.panelBorder
        }
        delegate: BarItem {}
        // O vídeo nativo dos monitores fica por cima do QML: suspenso enquanto o menu está aberto.
        onAboutToShow: ModalState.menusOpen += 1
        onAboutToHide: ModalState.menusOpen -= 1
    }

    component BarItem: MenuItem {
        id: item
        implicitHeight: 32
        leftPadding: 12
        rightPadding: 12
        contentItem: Item {
            implicitHeight: label.implicitHeight
            Text {
                id: label
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                text: item.text
                color: item.enabled ? Theme.text : Theme.textTertiary
                font.family: Theme.sans
                font.pixelSize: 13
            }
            Text {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                text: item.action && item.action.shortcut ? item.action.shortcut.toString() : ""
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
            }
        }
        background: Rectangle {
            x: 4
            width: item.width - 8
            radius: 5
            color: item.highlighted ? Theme.button : "transparent"
        }
    }

    component BarSeparator: MenuSeparator {
        contentItem: Rectangle {
            implicitHeight: 1
            color: Theme.panelBorder
        }
    }

    background: Rectangle {
        implicitHeight: 30
        color: Theme.panel
        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: 1
            color: Theme.panelBorder
        }
    }

    delegate: MenuBarItem {
        id: barItem
        leftPadding: 12
        rightPadding: 12
        contentItem: Text {
            text: barItem.text
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 13
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            radius: 5
            color: barItem.highlighted ? Theme.button : "transparent"
        }
    }

    BarMenu {
        title: qsTr("Arquivo")

        Action {
            text: qsTr("Configurações…")
            shortcut: "Ctrl+,"
            enabled: AppMenu.dialogsAvailable
            onTriggered: AppMenu.showPreferences()
        }
        BarSeparator {}
        Action {
            text: qsTr("Sair")
            shortcut: "Ctrl+Q"
            onTriggered: AppMenu.quit()
        }
    }

    BarMenu {
        title: qsTr("Ajuda")

        Action {
            text: qsTr("Atalhos de teclado")
            enabled: AppMenu.dialogsAvailable
            onTriggered: AppMenu.showShortcuts()
        }
        Action {
            text: qsTr("Site do 4clip")
            onTriggered: AppMenu.openWebsite()
        }
        Action {
            text: qsTr("Licenças de terceiros")
            enabled: AppMenu.noticesAvailable
            onTriggered: AppMenu.openThirdPartyNotices()
        }
        Action {
            text: qsTr("Abrir pasta de logs")
            onTriggered: AppMenu.openLogsFolder()
        }
        BarSeparator {}
        Action {
            text: qsTr("Sobre o 4clip")
            onTriggered: AppMenu.showAbout()
        }
    }
}
