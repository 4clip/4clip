#pragma once

#include "NdiAbi.h"

#include <QString>

#include <memory>

#include <obs.h>

namespace take {

class NdiSendWorker;
class ObsRawVideoOutput;
struct NdiVideoFormat;

// Liga um vídeo da libobs ao NdiSendWorker de uma saída NDI (quadros crus por um
// ObsRawVideoOutput, como o raw video do DistroAV). Dois jeitos:
// - program: o mix principal (obs_get_video(), o mesmo do telão e da gravação), convertido pela
//   libobs para UYVY na thread de vídeo (BT.709 limitado em HD, BT.601 abaixo de 720 linhas);
// - cena: um obs_view próprio com a cena no canal 0 e um vídeo dele (obs_view_add2 no formato
//   do program, mas em BGRA, sem conversão), para o preview ou um input. Trocar a cena desse
//   view (setScene) não reconecta nada.
// O callback roda na thread de vídeo da libobs: só entrega ao worker (que copia e volta).
class ObsNdiVideoFeed
{
public:
    explicit ObsNdiVideoFeed(NdiSendWorker &worker);
    ~ObsNdiVideoFeed();
    ObsNdiVideoFeed(const ObsNdiVideoFeed &) = delete;
    ObsNdiVideoFeed &operator=(const ObsNdiVideoFeed &) = delete;

    bool showProgram(QString *error);
    // `scene` pode ser nullptr (preview vazio: quadro preto). `fourCc` é BGRA (com alfa) ou BGRX.
    bool showScene(obs_source_t *scene, ndi::VideoFourCc fourCc, QString *error);
    // Só com um view ligado: aponta para outra cena (nullptr solta a atual).
    void setScene(obs_source_t *scene);
    obs_source_t *scene() const { return m_scene; }
    bool showsScene() const { return m_view != nullptr; }
    // Desliga os quadros e solta o view (e a cena que ele segurava).
    void disconnect();
    bool connected() const { return m_raw != nullptr; }

private:
    static void receive(void *param, video_data *frame);
    bool connectTo(video_t *video, const video_scale_info *conversion, const NdiVideoFormat &format, QString *error);
    bool createView(obs_source_t *scene, const obs_video_info &base, video_t **video, QString *error);
    void releaseView();

    NdiSendWorker &m_worker;
    obs_view_t *m_view = nullptr;
    obs_source_t *m_scene = nullptr; // a cena no view (a referência é do view)
    std::unique_ptr<ObsRawVideoOutput> m_raw;
    int m_width = 0;
    int m_height = 0;
};

} // namespace take
