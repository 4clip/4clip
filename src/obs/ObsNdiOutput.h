#pragma once

#include "Engine.h"
#include "NdiAbi.h"

#include <QString>

#include <memory>

#include <obs.h>

namespace fourclip {

class NdiSendWorker;
class ObsNdiAudioFeed;
class ObsNdiVideoFeed;

// Uma saída NDI ligada: o sender (pelo NdiSendWorker), o vídeo da fonte escolhida e o Master do
// 4clip no áudio. Trocar a fonte (show) mantém o sender, então o receptor não perde a fonte na
// rede. suspend/resume soltam e refazem só o vídeo (formato novo), também sem tocar no sender.
//
// Formato do vídeo por fonte: program em UYVY (opaco, o formato nativo do NDI), preview em BGRX
// (opaco) e input em BGRA, com o alfa da cena (título, navegador e imagem PNG sem fundo).
class ObsNdiOutput
{
public:
    struct Context
    {
        const ndi::NdiApi &api;
        audio_t *master = nullptr; // nullptr: o áudio da libobs
        int sampleRate = 0;
    };

    // Cria o sender com `name` e liga o áudio; nullptr (motivo em `error`) se o NDI recusar.
    static std::unique_ptr<ObsNdiOutput> create(const Context &context, const QString &name, QString *error);
    ~ObsNdiOutput();
    ObsNdiOutput(const ObsNdiOutput &) = delete;
    ObsNdiOutput &operator=(const ObsNdiOutput &) = delete;

    // Passa a mandar `source`. `scene` é a cena do preview ou do input (ignorada no program).
    bool show(const DisplayTarget &source, obs_source_t *scene, QString *error);
    // Mesma fonte, outra cena (preview mudou, cena refeita); nullptr solta a atual.
    void setScene(obs_source_t *scene);
    obs_source_t *scene() const;
    const DisplayTarget &source() const { return m_source; }
    void suspend();
    bool resume(obs_source_t *scene, QString *error);
    // O nome pedido ("4clip 3") e o que o NDI anuncia ("ESTUDIO (4clip 3)"; o pedido se o runtime
    // não diz).
    QString name() const { return m_name; }
    QString networkName() const;

private:
    explicit ObsNdiOutput(std::unique_ptr<NdiSendWorker> worker);
    static ndi::VideoFourCc fourCcFor(DisplayTarget::Kind kind);
    bool keepsVideo(const DisplayTarget &source) const;

    std::unique_ptr<NdiSendWorker> m_worker; // sai por último: junta a thread e destrói o sender
    std::unique_ptr<ObsNdiVideoFeed> m_video;
    std::unique_ptr<ObsNdiAudioFeed> m_audio;
    DisplayTarget m_source;
    QString m_name;
};

} // namespace fourclip
