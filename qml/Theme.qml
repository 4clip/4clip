pragma Singleton
import QtQuick

// Cores e medidas do design/STYLE.md. Use sempre estes tokens nas telas.
QtObject {
    readonly property color window: "#0B0C0F"
    readonly property color panel: "#14161B"
    readonly property color panelBorder: "#23262E"
    readonly property color card: "#1A1D23"
    readonly property color cardBorder: "#262A33"
    readonly property color field: "#0E1013"
    readonly property color fieldBorder: "#333844"
    readonly property color button: "#1E2128"
    readonly property color frame: "#101216"

    readonly property color text: "#E6E8EC"
    readonly property color textSecondary: "#9BA1AC"
    readonly property color textTertiary: "#7D8490"
    readonly property color textButton: "#C9CDD4"

    readonly property color accent: "#4F8BFF"
    readonly property color accentText: "#8AB4FF"
    readonly property color accentTextStrong: "#B5CEFF"
    readonly property color selected: "#17233D"
    readonly property color primary: "#3B6FE0"
    readonly property color switchOff: "#3A3F4A" // trilho do interruptor desligado
    readonly property color chipActive: "#1D3A6E" // número de uma saída ligada
    readonly property color chipActiveText: "#DCE8FF"

    readonly property color program: "#F04438"
    readonly property color programLabel: "#C8261B"
    readonly property color preview: "#22C55E"
    readonly property color previewLabel: "#15803D"
    readonly property color success: "#4ADE80"
    readonly property color successBg: "#12261A" // selo verde (ex.: contagem de conectados)
    readonly property color successBorder: "#1F4A2E" // borda do selo verde (código 2xx do webhook)
    readonly property color warning: "#EAB308"
    readonly property color warningText: "#FACC15"
    readonly property color warningBg: "#241F0E" // faixa de aviso (webhook pausado sozinho)
    readonly property color warningBorder: "#4A3F12"
    readonly property color neutralDot: "#4A505C" // ponto de status desligado
    readonly property color dangerBg: "#2A1717"
    readonly property color dangerBorder: "#5A2A2A"
    readonly property color dangerText: "#FFB4AB"
    // Barras e pontos de nível (impacto e teste de desempenho): verde, amarelo (warning) e vermelho.
    readonly property color levelGood: "#22C55E"
    readonly property color levelBad: "#F04438"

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
