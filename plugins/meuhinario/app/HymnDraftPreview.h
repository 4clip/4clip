#pragma once

#include "OutputAliases.h"
#include "HymnFrame.h"
#include "HymnSource.h"
#include "InputBinding.h"
#include "PluginTypes.h"

#include <QObject>

#include <optional>

namespace fourclip::plugin {
class PluginHost;
}

namespace fourclip::meuhinario {

class HymnDraftStanzas;
class PresentationHub;

// Prévia do "Adicionar input" de um input Hinário (FourclipPlugin::showDraft): o quadro que ele
// mostraria ao ser adicionado, com a configuração escolhida. Com primeiro hino, a primeira tela
// dele (como o hub faz ao adicionar); sem, a tela atual da apresentação
// escolhida (a principal, ou nada numa apresentação nova). A primeira tela é a da estrofe
// state.firstVerse (Presentation::startHymnAt; inválida: a primeira), e as estrofes do hino vão
// para o HymnDraftStanzas (lista e setas do diálogo). Só lê o hub: nenhum input, fila ou
// apresentação muda, nada vai ao ar. O único efeito é o do HymnSource: hino buscado na rede fica
// no cache. Enquanto o rascunho vale, redesenha só quando o quadro muda de fato (HymnFrame):
// passos de outra apresentação não regravam o PNG nem refazem a fonte da prévia no motor. O
// primeiro hino é buscado uma vez enquanto ele não muda (trocar a estrofe ou a configuração gera
// rascunho novo, com o mesmo hino); se a busca falhou, de novo no próximo rascunho ou quando a
// biblioteca muda (libraryChanged: a conta sincronizou, a rede voltou). Quadro PNG (FrameWriter)
// também com obs-browser: o panel.html só desenha inputs de verdade. O quadro sai como o do input
// no ar: a configuração e o fundo transparente do rascunho (PresentationHub::frameFor), no
// tamanho do projeto (FrameLook). O motor estica o PNG no canvas, então um quadro de tamanho fixo
// sairia deformado num projeto de outra proporção.
class HymnDraftPreview : public QObject
{
    Q_OBJECT

public:
    HymnDraftPreview(plugin::PluginHost *host, const PresentationHub *hub, HymnSource *source,
                     HymnDraftStanzas *stanzas, const QString &framesDir, QObject *parent = nullptr);

    void show(const plugin::Draft &draft);
    void clear();
    // A biblioteca mudou (AccountService::libraryChanged): o primeiro hino que não veio é buscado
    // de novo.
    void libraryChanged();

private:
    void draw();
    void forgetFirstHymn();
    bool keepsFirstHymn(const InputBinding &next) const;
    void hubChanged();
    void sendFirstHymn();
    void send(const Presentation &show);
    void send(const std::optional<HymnFrame> &frame);
    QString write(const HymnFrame &frame);

    plugin::PluginHost *m_host = nullptr;
    const PresentationHub *m_hub = nullptr;
    HymnSource *m_source = nullptr;
    HymnDraftStanzas *m_stanzas = nullptr;
    FrameWriter m_frames;
    FrameLook m_look;
    int m_draftId = 0; // 0: nenhum rascunho
    InputBinding m_binding;
    std::optional<Hymn> m_firstHymn; // o primeiro hino buscado (nullopt: não veio)
    bool m_fetching = false;         // busca do primeiro hino em andamento
    int m_fetchRound = 0;            // respostas de uma busca anterior são descartadas
    bool m_sent = false;             // já respondeu a este rascunho (m_drawn vale)
    std::optional<HymnFrame> m_drawn; // o último quadro enviado (nullopt: nada a mostrar)
};

} // namespace fourclip::meuhinario
