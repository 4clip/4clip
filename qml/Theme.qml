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
    readonly property ThemePalette palette: light ? lightPalette : darkPalette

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
    readonly property color audioThumb: palette.audioThumb // miniatura de input só de áudio (MultiCorder)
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


    readonly property ThemePalette darkPalette: DarkPalette {}
    readonly property ThemePalette lightPalette: LightPalette {}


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
    // Grade baixa (notebook de 768 px): só o nome e os botões abaixo da miniatura, que encolhe
    // até este mínimo; o vídeo fica com faixas dos lados e os botões nunca saem da vista.
    readonly property int inputCardFooterCompact: 56
    readonly property int inputCardMinThumb: 60
}
