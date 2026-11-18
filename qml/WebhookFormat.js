.pragma library

// Formatos das telas de Webhooks que não dependem do idioma (só do locale).

// Duração de uma entrega como no mockup: "142 ms", "2,1 s".
function duration(ms) {
    if (ms < 1000)
        return Math.round(ms) + " ms"
    return Number(ms / 1000).toLocaleString(Qt.locale(), "f", 1) + " s"
}
