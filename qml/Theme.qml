pragma Singleton
import QtQuick

// Cores e medidas do design/STYLE.md. Use sempre estes tokens nas telas: nada de hex solto.
// Dois temas, escolhidos em Configurações › Geral (App.preferences.theme). As cores trocam ao
// vivo, sem reiniciar: toda tela lê Theme.<token>, e o token aponta para a paleta da vez.
// Áreas de vídeo (monitores, miniaturas, multiview, saídas) ficam escuras nos dois temas.
QtObject {
    id: theme

    // true com o tema claro (escolhido, ou "Do sistema" com o macOS claro).
    readonly property bool light: App.preferences.theme.light
    readonly property Palette palette: light ? lightPalette : darkPalette

    // Superfícies
    readonly property color window: palette.window
    readonly property color panel: palette.panel
    readonly property color panelBorder: palette.panelBorder
    readonly property color card: palette.card
    readonly property color cardBorder: palette.cardBorder
    readonly property color field: palette.field
    readonly property color fieldBorder: palette.fieldBorder
    readonly property color button: palette.button
    readonly property color frame: palette.frame
    readonly property color scrim: palette.scrim // fundo atrás de diálogo
    readonly property color scrimStrong: palette.scrimStrong // atrás da tela de presets
    readonly property color hoverTint: palette.hoverTint // véu de hover/pressionado (com opacity)

    // Texto
    readonly property color text: palette.text
    readonly property color textSecondary: palette.textSecondary
    readonly property color textTertiary: palette.textTertiary
    readonly property color textButton: palette.textButton
    readonly property color strongText: palette.strongText // texto de destaque sobre botão neutro
    readonly property color textOnPrimary: palette.textOnPrimary // sobre primary, accent e etiquetas
    // Sobre primary/etiqueta onde o escuro sempre usou o texto comum (número do cartão, bus Master).
    readonly property color textOnStrong: palette.textOnStrong

    // Destaque e seleção
    readonly property color accent: palette.accent
    readonly property color accentText: palette.accentText
    readonly property color accentTextStrong: palette.accentTextStrong
    readonly property color selected: palette.selected
    readonly property color selectedText: palette.selectedText // texto sobre `selected`
    readonly property color primary: palette.primary
    readonly property color switchOff: palette.switchOff // trilho do interruptor desligado
    readonly property color switchKnob: palette.switchKnob
    readonly property color sliderHandle: palette.sliderHandle
    readonly property color chipActive: palette.chipActive // número de uma saída ligada
    readonly property color chipActiveText: palette.chipActiveText
    readonly property color swatchRing: palette.swatchRing // anel da cor escolhida (abas)

    // Estados do switcher
    readonly property color program: palette.program
    readonly property color programLabel: palette.programLabel
    readonly property color preview: palette.preview
    readonly property color previewLabel: palette.previewLabel
    readonly property color liveText: palette.liveText // texto da pílula ao vivo (sobre dangerBg)
    readonly property color quickPlayFill: palette.quickPlayFill
    readonly property color quickPlayBorder: palette.quickPlayBorder
    readonly property color success: palette.success
    readonly property color successBg: palette.successBg // selo verde (ex.: contagem de conectados)
    readonly property color successBorder: palette.successBorder // borda do selo verde (código 2xx do webhook)
    readonly property color warning: palette.warning
    readonly property color warningText: palette.warningText
    readonly property color warningBg: palette.warningBg // faixa de aviso (webhook pausado sozinho)
    readonly property color warningBorder: palette.warningBorder
    readonly property color neutralDot: palette.neutralDot // ponto de status desligado
    readonly property color dangerBg: palette.dangerBg
    readonly property color dangerBorder: palette.dangerBorder
    readonly property color dangerText: palette.dangerText
    // Barras e pontos de nível (impacto e teste de desempenho): verde, amarelo (warning) e vermelho.
    readonly property color levelGood: palette.levelGood
    readonly property color levelBad: palette.levelBad

    // Controles físicos: T-bar e fader do mixer.
    readonly property color tbarHandleActive: palette.tbarHandleActive
    readonly property color faderHandle: palette.faderHandle
    readonly property color faderHandlePressed: palette.faderHandlePressed
    readonly property color faderHandleBorder: palette.faderHandleBorder
    readonly property color faderGrip: palette.faderGrip

    // Vídeo: iguais nos dois temas (o quadro é escuro; o que fica por cima também).
    readonly property color video: "#000000"
    readonly property color videoText: "#FFFFFF"
    readonly property color videoLabel: "#E6E8EC" // nome/número sobre o quadro
    readonly property color videoTextSecondary: "#9BA1AC" // legenda sobre o quadro
    readonly property color videoTextTertiary: "#7D8490"
    readonly property color videoTextSoft: "#C9CDD4" // texto de apoio do overlay sobre o quadro
    readonly property color videoBackdrop: "#0B0C0F" // base das faixas com Qt.alpha (multiview)
    readonly property color videoFrame: "#101216" // quadro vazio do multiview
    readonly property color videoFrameBorder: "#262A33"
    readonly property color videoAccent: "#4F8BFF" // etiqueta OV sobre o program
    readonly property color videoPlaceholder: "#15171C" // monitor sem sinal (motor simulado)
    readonly property color videoPlaceholderSlide: "#0F1A2E" // monitor com slide de apresentação
    readonly property color videoPlaceholderLine: "#8A909B" // contorno do desenho do slide
    readonly property color videoOverlay: "#CC0B0C0F" // selo/barra sobre o quadro
    readonly property color videoOverlayStrong: "#E60B0C0F"
    readonly property color videoOverlayPressed: "#E64F8BFF"
    readonly property color videoOverlayBorder: "#55FFFFFF"
    readonly property color videoOverlayBorderSoft: "#33FFFFFF"
    readonly property color videoShade: "#99000000" // escurece a miniatura (ex.: arquivo faltando)

    // Dado, não aparência: cor que o chroma key começa removendo (verde de fundo de estúdio).
    readonly property string chromaKeyDefault: "#1FA34A" // texto: vai assim para o projeto

    // As duas paletas têm os mesmos nomes; só os valores mudam.
    component Palette: QtObject {
        required property color window
        required property color panel
        required property color panelBorder
        required property color card
        required property color cardBorder
        required property color field
        required property color fieldBorder
        required property color button
        required property color frame
        required property color scrim
        required property color scrimStrong
        required property color hoverTint
        required property color text
        required property color textSecondary
        required property color textTertiary
        required property color textButton
        required property color strongText
        required property color textOnPrimary
        required property color textOnStrong
        required property color accent
        required property color accentText
        required property color accentTextStrong
        required property color selected
        required property color selectedText
        required property color primary
        required property color switchOff
        required property color switchKnob
        required property color sliderHandle
        required property color chipActive
        required property color chipActiveText
        required property color swatchRing
        required property color program
        required property color programLabel
        required property color preview
        required property color previewLabel
        required property color liveText
        required property color quickPlayFill
        required property color quickPlayBorder
        required property color success
        required property color successBg
        required property color successBorder
        required property color warning
        required property color warningText
        required property color warningBg
        required property color warningBorder
        required property color neutralDot
        required property color dangerBg
        required property color dangerBorder
        required property color dangerText
        required property color levelGood
        required property color levelBad
        required property color tbarHandleActive
        required property color faderHandle
        required property color faderHandlePressed
        required property color faderHandleBorder
        required property color faderGrip
    }

    // Escuro: o tema original do design/STYLE.md (não mude sem atualizar o mockup).
    readonly property Palette darkPalette: Palette {
        window: "#0B0C0F"
        panel: "#14161B"
        panelBorder: "#23262E"
        card: "#1A1D23"
        cardBorder: "#262A33"
        field: "#0E1013"
        fieldBorder: "#333844"
        button: "#1E2128"
        frame: "#101216"
        scrim: "#99000000"
        scrimStrong: "#CC000000"
        hoverTint: "#FFFFFF"
        text: "#E6E8EC"
        textSecondary: "#9BA1AC"
        textTertiary: "#7D8490"
        textButton: "#C9CDD4"
        strongText: "#FFFFFF"
        textOnPrimary: "#FFFFFF"
        textOnStrong: "#E6E8EC"
        accent: "#4F8BFF"
        accentText: "#8AB4FF"
        accentTextStrong: "#B5CEFF"
        selected: "#17233D"
        selectedText: "#FFFFFF"
        primary: "#3B6FE0"
        switchOff: "#3A3F4A"
        switchKnob: "#FFFFFF"
        sliderHandle: "#FFFFFF"
        chipActive: "#1D3A6E"
        chipActiveText: "#DCE8FF"
        swatchRing: "#FFFFFF"
        program: "#F04438"
        programLabel: "#C8261B"
        preview: "#22C55E"
        previewLabel: "#15803D"
        liveText: "#FFFFFF"
        quickPlayFill: "#14301F"
        quickPlayBorder: "#1F5A35"
        success: "#4ADE80"
        successBg: "#12261A"
        successBorder: "#1F4A2E"
        warning: "#EAB308"
        warningText: "#FACC15"
        warningBg: "#241F0E"
        warningBorder: "#4A3F12"
        neutralDot: "#4A505C"
        dangerBg: "#2A1717"
        dangerBorder: "#5A2A2A"
        dangerText: "#FFB4AB"
        levelGood: "#22C55E"
        levelBad: "#F04438"
        tbarHandleActive: "#FFFFFF"
        faderHandle: "#D9DCE1"
        faderHandlePressed: "#FFFFFF"
        faderHandleBorder: "#0B0C0F"
        faderGrip: "#7D8490"
    }

    // Claro: para salas iluminadas. Texto com contraste AA (≥ 4,5:1) sobre janela, painel,
    // cartão, campo e botão; vermelho do program e verde do preview com o mesmo significado.
    // Razões conferidas no design/STYLE.md ("Tema claro").
    readonly property Palette lightPalette: Palette {
        window: "#E9ECF1"
        panel: "#F6F7F9"
        panelBorder: "#D3D8E0"
        card: "#FFFFFF"
        cardBorder: "#D3D8E0"
        field: "#FFFFFF"
        fieldBorder: "#868D9A"
        button: "#EEF0F4"
        frame: "#DFE3E9"
        scrim: "#66000000"
        scrimStrong: "#99000000"
        hoverTint: "#000000"
        text: "#12151A"
        textSecondary: "#454C58"
        textTertiary: "#565D6A"
        textButton: "#262B33"
        strongText: "#12151A"
        textOnPrimary: "#FFFFFF"
        textOnStrong: "#FFFFFF"
        accent: "#2563EB"
        accentText: "#1D4ED8"
        accentTextStrong: "#1E3A8A"
        selected: "#DCE6FB"
        selectedText: "#0F2A66"
        primary: "#2563EB"
        switchOff: "#868D9A"
        switchKnob: "#FFFFFF"
        sliderHandle: "#FFFFFF"
        chipActive: "#CFDFFC"
        chipActiveText: "#123A80"
        swatchRing: "#12151A"
        program: "#C81E1E"
        programLabel: "#C8261B"
        preview: "#16A34A"
        previewLabel: "#15803D"
        liveText: "#8F1D14"
        quickPlayFill: "#DCF3E3"
        quickPlayBorder: "#5FB47F"
        success: "#166534"
        successBg: "#DCF3E3"
        successBorder: "#8FD0A6"
        warning: "#8A5A00"
        warningText: "#734700"
        warningBg: "#FEF3C7"
        warningBorder: "#E3B341"
        neutralDot: "#868D9A"
        dangerBg: "#FDECEA"
        dangerBorder: "#F0A9A2"
        dangerText: "#A3211A"
        levelGood: "#16A34A"
        levelBad: "#C81E1E"
        tbarHandleActive: "#2563EB"
        faderHandle: "#FFFFFF"
        faderHandlePressed: "#E3E7ED"
        faderHandleBorder: "#6B7280"
        faderGrip: "#6B7280"
    }

    // Fontes do design (Inter, JetBrains Mono) quando instaladas; senão, as do sistema.
    // Etapa futura: embutir as duas fontes (licença OFL) no app.
    readonly property var installedFamilies: Qt.fontFamilies()
    readonly property string sans: firstInstalled(["Inter", "SF Pro Text", "Segoe UI"], Qt.application.font.family)
    readonly property string mono: firstInstalled(["JetBrains Mono", "SF Mono", "Menlo", "Consolas"], "monospace")

    function firstInstalled(candidates, fallback) {
        for (const family of candidates) {
            if (installedFamilies.indexOf(family) >= 0)
                return family
        }
        return fallback
    }

    readonly property int radiusWindow: 12
    readonly property int radiusCard: 9
    readonly property int radiusControl: 8

    // Cartão de input da grade: altura da área abaixo da miniatura (nome, detalhe, botões).
    readonly property int inputCardFooter: 76
}
