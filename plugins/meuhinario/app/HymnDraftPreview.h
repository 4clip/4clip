#pragma once

#include "FrameWriter.h"
#include "HymnFrame.h"
#include "HymnSource.h"
#include "InputBinding.h"
#include "PluginTypes.h"

#include <QObject>

#include <optional>

namespace take::plugin {
class PluginHost;
}

namespace take::meuhinario {

class PresentationHub;

// Prévia do "Adicionar input" de um input Hinário (TakePlugin::showDraft): o quadro que ele
// mostraria ao ser adicionado, com a configuração escolhida. Com primeiro hino, a primeira tela
// dele (Presentation::startHymn, como o hub faz ao adicionar); sem, a tela atual da apresentação
// escolhida (a principal, ou nada numa apresentação nova). Só lê o hub: nenhum input, fila ou
// apresentação muda, nada vai ao ar. O único efeito é o do HymnSource: hino buscado na rede fica
// no cache. Enquanto o rascunho vale, redesenha só quando o quadro muda de fato (HymnFrame):
// passos de outra apresentação não regravam o PNG nem refazem a fonte da prévia no motor. O
// primeiro hino é buscado uma vez por rascunho; se a busca falhou, de novo quando a biblioteca
// muda (libraryChanged: a conta sincronizou, a rede voltou). Quadro PNG (FrameWriter) também com
// obs-browser: o panel.html só desenha inputs de verdade.
class HymnDraftPreview : public QObject
{
    Q_OBJECT

public:
    HymnDraftPreview(plugin::PluginHost *host, const PresentationHub *hub, HymnSource *source,
                     const QString &framesDir, QObject *parent = nullptr);

    void show(const plugin::Draft &draft);
    void clear();
    // A biblioteca mudou (AccountService::libraryChanged): o primeiro hino que não veio é buscado
    // de novo.
    void libraryChanged();

private:
    void draw();
    void hubChanged();
    void sendFirstHymn();
    void send(const Presentation &show);
    void send(const std::optional<HymnFrame> &frame);

    plugin::PluginHost *m_host = nullptr;
    const PresentationHub *m_hub = nullptr;
    HymnSource *m_source = nullptr;
    FrameWriter m_frames;
    int m_draftId = 0; // 0: nenhum rascunho
    InputBinding m_binding;
    std::optional<Hymn> m_firstHymn; // o primeiro hino buscado (nullopt: não veio)
    bool m_fetching = false;         // busca do primeiro hino em andamento
    bool m_sent = false;             // já respondeu a este rascunho (m_drawn vale)
    std::optional<HymnFrame> m_drawn; // o último quadro enviado (nullopt: nada a mostrar)
};

} // namespace take::meuhinario
