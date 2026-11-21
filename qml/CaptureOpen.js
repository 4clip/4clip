.pragma library

// Desenvolvimento: lê os --open de capturas e testes manuais que trazem dados. Nada aqui roda sem
// --open; o diálogo de produção só recebe o resultado já pronto.

// "<plugin>:<tipo>[:chave=valor,...]" → {plugin, type, state}. Cada valor é lido como JSON quando
// for JSON válido (firstHymn=15 vira número, ativo=true vira booleano); senão fica texto. Texto que
// parece número vai entre aspas (nome="2024"); "015" não é JSON e fica texto.
function pluginDraft(spec) {
    const parts = spec.split(":")
    const state = {}
    for (const pair of parts.slice(2).join(":").split(",")) {
        const equals = pair.indexOf("=")
        if (equals > 0)
            state[pair.substring(0, equals)] = jsonOrText(pair.substring(equals + 1))
    }
    return { plugin: parts[0], type: parts[1] || "", state: state }
}

function jsonOrText(value) {
    try {
        return JSON.parse(value)
    } catch (error) {
        return value
    }
}
