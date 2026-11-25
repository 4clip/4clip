#pragma once

#include "BibleReading.h"
#include "DisplayStyle.h"
#include "InputId.h"
#include "ReadingView.h"
#include "SlideOutput.h"

#include <QSet>
#include <QString>

namespace fourclip::plugin {
class PluginHost;
}

namespace fourclip::biblia {

class LoadedVersions;

// Desenho de cada input Bíblia: monta a tela (ReadingView) e a manda ao panel.html ou ao quadro
// PNG (plugincommon::SlideOutput), e escreve a linha do cartão: "Salmos 23:1 · 1/6",
// "Salmos 23:1 · oculto", "Nenhuma passagem", "Versão BT não baixada", "Carregando a Bíblia…".
// Versão baixada e ainda não carregada: pede a carga (LoadedVersions::load) e desenha só o
// fundo até ela chegar; quem recebe `loaded` desenha de novo. Versão que falhou ao carregar
// (markFailed) não é pedida de novo até forgetFailures (versões mudaram).
class ReadingOutput
{
public:
    ReadingOutput(plugin::PluginHost *host, LoadedVersions *versions, const ReadingView &view, const QString &framesDir);

    void redraw(InputId input, const DisplayStyle &style, const BibleReading &reading);
    QString statusOf(const DisplayStyle &style, const BibleReading &reading) const;
    // Input que saiu do preset: solta o quadro e a página.
    void forget(InputId input) { m_output.forget(input); }
    void markFailed(const QString &versionId) { m_failed.insert(versionId); }
    void forgetFailures() { m_failed.clear(); }

private:
    void requestLoad(const QString &versionId);

    plugin::PluginHost *m_host = nullptr;
    LoadedVersions *m_versions = nullptr;
    ReadingView m_view;
    plugincommon::SlideOutput m_output;
    QSet<QString> m_failed;
};

} // namespace fourclip::biblia
