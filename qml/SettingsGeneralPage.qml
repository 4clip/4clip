pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Configurações › Geral (mockup SettingsGeneral, seção "Aplicativo"): preferências deste
// computador. Valem para o 4clip inteiro e não vão no preset; o formato de vídeo fica em
// Vídeo e saída, que é do projeto.
ColumnLayout {
    id: page

    readonly property var prefs: App.preferences
    readonly property var startup: App.presets.startupPreset
    readonly property bool hasStartupPreset: startup.path.length > 0
    // O texto acompanha o interruptor: ligado diz o que abre; desligado, o que abriria.
    readonly property string startupStatus: startup.missingName.length > 0
        ? qsTr("“%1” não existe mais e nada abre ao iniciar").arg(startup.missingName)
        : !hasStartupPreset ? qsTr("Salve um preset para escolher qual abre ao iniciar")
        : startup.on ? qsTr("Abre “%1” automaticamente ao abrir o 4clip").arg(startup.name)
        : qsTr("Ligue para abrir “%1” ao iniciar").arg(startup.name)

    spacing: 16

    // A pasta pode ter sumido (disco externo) e o espaço livre mudado desde a última vez.
    Component.onCompleted: prefs.refreshMediaFolder()

    // Um botão por tema; muda na hora, sem reiniciar.
    component ThemeChoice: TChoiceButton {
        required property int mode

        Layout.fillWidth: true
        Layout.preferredWidth: 1
        chosen: page.prefs.theme.mode === mode
        Accessible.checkable: true
        Accessible.checked: chosen
        onClicked: page.prefs.theme.mode = mode
    }

    SettingsPageHeader {
        Layout.fillWidth: true
        title: qsTr("Geral")
        description: qsTr("Idioma, tema e pasta de mídia valem para o 4clip inteiro neste computador, em qualquer preset.")
    }

    SettingsCard {
        Layout.fillWidth: true
        title: qsTr("Aplicativo")
        description: qsTr("Preferências deste computador.")

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: 12
            rowSpacing: 12

            FormField {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                label: qsTr("Idioma")
                info: qsTr("A interface muda na hora, sem reiniciar. Outros idiomas aparecem aqui quando a tradução deles estiver pronta.")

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

            FormField {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                label: qsTr("Tema")

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    Accessible.role: Accessible.Grouping
                    Accessible.name: qsTr("Tema")

                    ThemeChoice {
                        text: qsTr("Escuro")
                        mode: ThemePreference.Dark
                    }
                    ThemeChoice {
                        text: qsTr("Claro")
                        mode: ThemePreference.Light
                    }
                    ThemeChoice {
                        text: qsTr("Do sistema")
                        mode: ThemePreference.System
                    }
                }
            }
        }

        MediaFolderField {
            Layout.fillWidth: true
        }

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: 12
            rowSpacing: 8

            TSwitchRow {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.fillHeight: true
                title: qsTr("Abrir último preset ao iniciar")
                info: qsTr("É a mesma opção \"Abrir ao iniciar\" da tela de presets.")
                status: page.startupStatus
                statusIsWarning: page.startup.missingName.length > 0
                checked: page.startup.on
                enabled: page.hasStartupPreset
                opacity: enabled ? 1 : 0.45
                onToggled: on => App.presets.setOpenLastAtStartup(on)
            }
            TSwitchRow {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.fillHeight: true
                title: qsTr("Confirmar antes de fechar")
                status: qsTr("Pergunta antes de sair se estiver gravando, transmitindo ou com uma saída externa ligada")
                checked: page.prefs.confirmClose
                onToggled: on => page.prefs.confirmClose = on
            }
            TSwitchRow {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.fillHeight: true
                title: qsTr("Impedir repouso do computador")
                status: qsTr("Enquanto o 4clip estiver aberto, a tela e o computador não dormem sozinhos")
                checked: page.prefs.preventSleep
                onToggled: on => page.prefs.preventSleep = on
            }
            // A mesma opção de Configurações › Sobre, onde ficam a versão e o "Procurar atualizações…".
            TSwitchRow {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.fillHeight: true
                title: qsTr("Verificar atualizações")
                status: qsTr("Uma vez por dia; nunca baixa nem instala durante uma transmissão")
                enabled: App.updates.state !== UpdateController.State.Unavailable
                opacity: enabled ? 1 : 0.45
                checked: App.updates.autoCheck
                onToggled: on => App.updates.autoCheck = on
            }
        }
    }

    // Boas-vindas e tour (design/mockup/Onboarding e OnboardingTour) podem ser revistos.
    SettingsCard {
        Layout.fillWidth: true
        title: qsTr("Primeiros passos")
        description: qsTr("O tour usa um preset de treino: nada vai ao ar e nenhum preset seu é alterado.")

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            TButton {
                text: qsTr("Rever as boas-vindas")
                onClicked: App.onboarding.showWelcome()
            }
            TButton {
                text: qsTr("Fazer o tour do primeiro evento")
                onClicked: App.tour.start()
            }
            Item { Layout.fillWidth: true }
        }
    }
}
