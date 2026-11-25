import QtQuick

// Textos da atualização (App.updates; design/mockup/Updates.dc.html). O C++ só dá estados e
// problemas; o texto nasce aqui, no idioma atual (ele muda ao vivo).
QtObject {
    id: texts

    readonly property var updates: App.updates
    readonly property string siteUrl: "https://airo-app.github.io"

    function megabytes(bytes) {
        return qsTr("%1 MB").arg(Math.max(1, Math.round(bytes / 1000000)))
    }

    function percent() {
        return texts.updates.packageSize > 0 ? Math.floor(100 * texts.updates.received / texts.updates.packageSize) : 0
    }

    function lastChecked() {
        const when = texts.updates.lastChecked
        return isNaN(when.getTime()) ? "" : Qt.formatDateTime(when, Qt.locale().dateTimeFormat(Locale.ShortFormat))
    }

    // A linha de estado de Configurações › Sobre.
    function status() {
        switch (texts.updates.state) {
        case UpdateController.State.Unavailable:
            return qsTr("Esta cópia do Airo não se atualiza sozinha. As versões novas ficam no site.")
        case UpdateController.State.Checking:
            return qsTr("Procurando atualizações…")
        case UpdateController.State.Available:
            return qsTr("A versão %1 está disponível.").arg(texts.updates.availableVersion)
        case UpdateController.State.Downloading:
            return qsTr("Baixando a versão %1: %2%.").arg(texts.updates.availableVersion).arg(texts.percent())
        case UpdateController.State.Ready:
            return qsTr("A versão %1 instala ao reiniciar ou ao fechar o Airo.").arg(texts.updates.availableVersion)
        case UpdateController.State.UpToDate:
            return qsTr("Você tem a versão mais nova. Última procura: %1.").arg(texts.lastChecked())
        }
        return qsTr("Ainda não procurou atualizações.")
    }

    function problem() {
        switch (texts.updates.problem) {
        case UpdateController.Problem.Offline:
            return qsTr("Sem conexão com o site do Airo. Confira a internet e tente de novo.")
        case UpdateController.Problem.BadSignature:
            return qsTr("A atualização encontrada não tem a assinatura do Airo e foi ignorada.")
        case UpdateController.Problem.BadFeed:
            return qsTr("O aviso de versão nova veio com erro e foi ignorado. Tente de novo mais tarde.")
        case UpdateController.Problem.CorruptDownload:
            return qsTr("O arquivo baixado não confere com o publicado e foi apagado. Tente de novo.")
        }
        return ""
    }

    // Por que esta cópia não se troca sozinha (o download fica para o site).
    function block() {
        switch (texts.updates.installBlock) {
        case UpdateController.InstallBlock.ReadOnlyLocation:
            return Qt.platform.os === "osx"
                ? qsTr("O Airo está abrindo direto do DMG ou de uma pasta protegida. Arraste-o para Aplicativos para ele poder se atualizar.")
                : qsTr("A pasta do Airo é só de leitura. Baixe a versão nova pelo site.")
        case UpdateController.InstallBlock.NoPermission:
            return qsTr("Sem permissão para trocar o Airo nesta pasta. Baixe a versão nova pelo site.")
        case UpdateController.InstallBlock.NotPackaged:
            return qsTr("Esta cópia do Airo não veio do pacote do site e não se atualiza sozinha.")
        }
        return ""
    }

    function live() {
        return texts.updates.interruptedByLive
            ? qsTr("O download parou porque algo foi ao ar. Continue quando tudo sair do ar.")
            : qsTr("Algo está no ar: baixar e instalar ficam para quando tudo sair do ar.")
    }

    // O botão discreto da barra superior.
    function chip() {
        switch (texts.updates.state) {
        case UpdateController.State.Downloading:
            return qsTr("Baixando %1%").arg(texts.percent())
        case UpdateController.State.Ready:
            return qsTr("Reiniciar para atualizar")
        }
        return qsTr("Airo %1 disponível").arg(texts.updates.availableVersion)
    }

    // Uma novidade por linha, sem o marcador de lista do texto da release.
    function noteLines() {
        return texts.updates.notes.split("\n").map(line => line.replace(/^\s*[-*•]\s*/, "").trim())
            .filter(line => line.length > 0)
    }
}
