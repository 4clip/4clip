#pragma once

#include "BrowserSource.h"
#include "Input.h"
#include "ObsSequencePlayer.h"
#include "ObsSourceFactory.h"
#include "PluginOutputs.h"
#include "Project.h"
#include "VideoProcessing.h"

#include <QList>

#include <obs.hpp>

#include <functional>
#include <memory>
#include <unordered_map>
#include <vector>

namespace fourclip {

// Duas cenas privadas da libobs por input. O switcher troca cenas, nunca fontes soltas.
//   cena externa   o que vai ao ar: o item do conteúdo + as camadas (outros inputs por cima)
//   cena conteúdo  as fontes do próprio input (fundo + câmera, fundo + texto...); Lista e
//                  Slides ganham um ObsSequencePlayer aqui
// As abas das propriedades agem em pontos fixos: Imagem nos filtros da cena conteúdo,
// Posição no item do conteúdo, Áudio nas fontes, Camadas nos outros itens da cena externa.
class ObsInputScenes
{
public:
    // Posição de uma sequência mudou (thread do Qt).
    using SequenceCallback = std::function<void(InputId input, int index, int count)>;
    // Falha que o operador precisa ver (ex.: PDF que não abre).
    using ErrorCallback = std::function<void(const QString &message)>;

    void setCallbacks(SequenceCallback onSequence, ErrorCallback onError);

    // Todos os inputs, já com as abas das propriedades aplicadas (inclusive camadas).
    void rebuild(const QList<Input> &inputs, const ObsSourceFactory &factory, const VideoFormat &format);
    void add(const Input &input, const ObsSourceFactory &factory, const VideoFormat &format);
    // Troca as fontes mantendo as mesmas cenas: o input continua no ar onde já estava.
    void update(const Input &input, const ObsSourceFactory &factory, const VideoFormat &format);
    void remove(InputId input);
    void clear();

    void stepSequence(InputId input, int delta);
    // Input de plugin: troca a imagem na mesma fonte (ObsFrameSource, sem recriar a cena), em
    // memória ou de um arquivo. O último quadro de cada input é lembrado e reaplicado quando a
    // cena é refeita, enquanto o input for do mesmo plugin (PluginOutputs).
    void setFrame(InputId input, const QString &imageFile) { setPluginFrame(input, {imageFile, {}}); }
    void setFrameImage(InputId input, const QImage &image) { setPluginFrame(input, {{}, image}); }
    // Input de plugin: página web (fonte web local) no lugar do quadro, por cima da imagem, que
    // fica vazia. Lembrada como os quadros; página vazia tira a fonte e volta ao quadro.
    void setWebPage(InputId input, const BrowserSource &page, const VideoFormat &format);
    // Input Navegador: recarrega as páginas do input (sem recriar a fonte).
    void reloadBrowser(InputId input);

    // Abas das propriedades, aplicadas sem recriar fontes.
    void setImage(InputId input, const ImageAdjust &image);
    void setPlacement(InputId input, const Placement &placement, const VideoFormat &format);
    // Enquadramento da fonte de vídeo (ObsFrameFit); sem fonte de vídeo (placeholder), nada.
    void setFrameFit(InputId input, FrameFit fit, const VideoFormat &format);
    void setAudio(InputId input, const InputAudio &audio);
    // Mudo do input em todas as fontes com som; a página do Navegador sem "Áudio da página"
    // continua muda.
    void setMuted(InputId input, bool muted);
    // Input Stream: "Receber o áudio do stream" desligado cala a fonte (sem recriá-la), somado ao
    // mudo do input.
    void setStreamAudio(InputId input, bool receive);
    void setLayers(InputId input, const QList<InputLayer> &layers, const VideoFormat &format);
    // Filtro de redimensionamento de todos os itens, já e nas cenas refeitas depois.
    void setScaleQuality(VideoProcessing::ScaleQuality quality);

    // Fonte de mídia controlável do input (vídeo, item de vídeo da lista), sem transferir posse;
    // nullptr se ele não tem. E os inputs que têm uma, com a fonte.
    obs_source_t *mediaSource(InputId input) const;
    std::vector<std::pair<InputId, obs_source_t *>> mediaSources() const;
    // A fonte que o "Solo nos fones" escuta (sem transferir posse) ou nullptr: a primeira com som
    // que não está calada por configuração (página sem "Áudio da página", Stream sem áudio). Uma
    // só: o anel do solo tem um produtor. Lista: o item atual. Quem a segura (ObsInputAudioTap)
    // precisa soltá-la antes de as fontes serem refeitas (e antes da espera do ObsSourceRelease
    // aqui dentro): ObsSourcesRebuild em volta de rebuild, update, remove, setWebPage e
    // setStreamAudio. Caminho novo que refaz fontes precisa do mesmo.
    obs_source_t *soloSource(InputId input) const;
    // Fontes com som que o medidor do input mede (sem transferir posse): todas as do input
    // (Lista: todos os itens), menos as caladas por configuração (página sem "Áudio da página",
    // Stream sem áudio). O mudo do input não tira nenhuma: ele mede e a interface esmaece.
    std::vector<obs_source_t *> meteredSources(InputId input) const;
    // "Repetir" do input Vídeo na própria fonte (ffmpeg_source "looping"): o update só desse
    // campo não reabre o arquivo, então o vídeo segue de onde está. Lista e Slides: nada (cada
    // item tem a própria fonte, sempre sem repetir; a repetição é do ObsSequencePlayer).
    void setMediaLooping(InputId input, bool looping);

    // Fontes com contador de sinal (inputs Stream e NDI), sem transferir posse.
    std::vector<std::pair<InputId, obs_source_t *>> probedSources() const;

    // Input Navegador com "Pausar fora do ar": a página só roda no preview e no program.
    bool pausesOffAir(InputId input) const;

    // Fonte da cena do input (sem transferir posse) ou nullptr se o input não existe.
    obs_source_t *sceneSource(InputId input) const;
    // Cena conteúdo do input (sem transferir posse; os filtros da aba Imagem estão nela) ou
    // nullptr. Para o quadro cru do conta-gotas (ObsInputFrame).
    obs_scene_t *contentScene(InputId input) const;

private:
    struct Entry
    {
        OBSSceneAutoRelease outer;
        OBSSceneAutoRelease content;
        obs_sceneitem_t *contentItem = nullptr; // dentro de `outer`, sem posse
        std::vector<ObsLayer> layers;           // fontes do próprio input, na cena conteúdo
        std::unique_ptr<ObsSequencePlayer> player; // só Lista e Slides
        ObsLayer webPage;                          // só input de plugin com página (setWebPage)
        obs_sceneitem_t *webPageItem = nullptr;    // dentro de `content`, sem posse
        obs_sceneitem_t *frameItem = nullptr;      // a camada LayerFit::Frame em `content`, sem posse
        QString plugin;                            // id do plugin (só input de plugin)
        bool pausesOffAir = false;                 // input Navegador com "Pausar quando fora do ar"
        bool muted = false;                        // mudo do input (♪ do cartão)
        bool silentPage = false;                   // input Navegador sem "Áudio da página"
        bool silentWebPage = false;                // página do plugin sem "Áudio da página"
        bool silentStream = false;                 // Stream ou NDI sem "Receber o áudio" da fonte
        InputAudio audio;                          // aba Áudio, para a página do plugin que chega depois
    };

    Entry *find(InputId input);
    Entry buildScene(const Input &input, const ObsSourceFactory &factory, const VideoFormat &format) const;
    void applyOwnTabs(Entry &entry, const Input &input, const VideoFormat &format);
    static std::vector<obs_source_t *> audioSources(const Entry &entry);
    static void applyMute(const Entry &entry);
    static bool isSilenced(const Entry &entry, obs_source_t *source);
    static bool audible(const Entry &entry, obs_source_t *source);
    static std::vector<obs_source_t *> audibleSources(const Entry &entry);
    static std::vector<obs_source_t *> layerSources(const Entry &entry);
    static void releaseSources(Entry &entry);
    void fillScene(Entry &entry, const Input &input, const ObsSourceFactory &factory, const VideoFormat &format) const;
    std::unique_ptr<ObsSequencePlayer> makePlayer(obs_scene_t *scene, const Input &input, const ObsSourceFactory &factory,
                                                  const VideoFormat &format) const;
    QList<MediaItem> slidePages(const Input &input, const VideoFormat &format) const;
    static obs_sceneitem_t *addLayer(obs_scene_t *scene, const ObsLayer &layer, const VideoFormat &format);
    static void removeAllItems(obs_scene_t *scene);

    void setPluginFrame(InputId input, const PluginFrame &frame);
    void applyFrame(Entry &entry, InputId input) const;
    void applyPluginSource(Entry &entry, InputId input, const VideoFormat &format) const;
    static void showWebPage(Entry &entry, const BrowserSource &page, const QString &name, const VideoFormat &format);
    static void dropWebPage(Entry &entry);
    void applyScaleFilter(const Entry &entry) const;

    std::unordered_map<InputId, Entry> m_entries;
    PluginOutputs m_pluginOutputs; // quadros e páginas dos inputs de plugin
    SequenceCallback m_onSequence;
    ErrorCallback m_onError;
    obs_scale_type m_scaleFilter = OBS_SCALE_BICUBIC;
};

} // namespace fourclip
