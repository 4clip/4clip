#pragma once

#include "BibleBinding.h"
#include "BibleReading.h"
#include "FrameWriter.h"
#include "PluginTypes.h"
#include "ReadingView.h"

#include <QObject>

#include <optional>

namespace fourclip::plugin {
class PluginHost;
}

namespace fourclip::biblia {

class LoadedVersions;
class ReadingHub;

// Prévia do "Adicionar input" de um input Bíblia (FourclipPlugin::showDraft): o quadro que ele
// mostraria ao ser adicionado, no estilo do rascunho. Com firstPassage, a tela do versículo
// escolhido (state.firstPassage.verse, ou o começo da passagem); sem, a tela atual da leitura do
// preset. Versão ainda não carregada: quadro vazio (o diálogo avisa), pede a carga e manda o
// quadro quando ela chega, se o rascunho ainda vale. Só lê: nunca muda leitura, fila nem
// inputs. Quadro PNG (FrameWriter, pasta própria) também com obs-browser; quadro igual ao último
// enviado não é regravado.
class BibleDraftPreview : public QObject
{
    Q_OBJECT

public:
    BibleDraftPreview(plugin::PluginHost *host, const ReadingHub *hub, LoadedVersions *versions,
        const QString &framesDir, QObject *parent = nullptr);

    void show(const plugin::Draft &draft);
    void clear();

private:
    void draw();
    BibleReading readingOf() const;
    void send(const std::optional<ReadingFrame> &frame);

    plugin::PluginHost *m_host = nullptr;
    const ReadingHub *m_hub = nullptr;
    LoadedVersions *m_versions = nullptr;
    plugincommon::FrameWriter m_frames;
    int m_draftId = 0; // 0: nenhum rascunho
    BibleBinding m_binding;
    bool m_sent = false; // já respondeu a este rascunho (m_drawn vale)
    std::optional<ReadingFrame> m_drawn;
};

} // namespace fourclip::biblia
