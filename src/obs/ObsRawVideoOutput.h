#pragma once

#include <QString>

#include <memory>

#include <obs.hpp>

namespace fourclip {

// Quadros crus de um vídeo da libobs (o mix principal ou o de um obs_view) entregues a um
// callback, por uma saída privada só de vídeo ("fourclip_raw_video"). Nesta libobs um
// video_output_connect solto não liga o mix: sem raw_active ele não copia nada da GPU. A saída
// faz o mesmo que a gravação (obs_output_begin_data_capture → raw_active), como o DistroAV.
//
// O callback roda na thread de vídeo da libobs. Destruir solta a saída: obs_output_destroy para
// e espera o fim da captura, então depois do destrutor nenhum quadro chega mais.
class ObsRawVideoOutput
{
public:
    using Receiver = void (*)(void *param, video_data *frame);

    // `conversion` nullptr: o formato do próprio vídeo. nullptr (motivo em `error`) se a libobs
    // recusar.
    static std::unique_ptr<ObsRawVideoOutput> start(video_t *video, const video_scale_info *conversion,
                                                    Receiver receiver, void *param, QString *error);
    ~ObsRawVideoOutput();
    ObsRawVideoOutput(const ObsRawVideoOutput &) = delete;
    ObsRawVideoOutput &operator=(const ObsRawVideoOutput &) = delete;

private:
    ObsRawVideoOutput(Receiver receiver, void *param);
    static void registerType();
    static bool isRegistered();
    static void *create(obs_data_t *settings, obs_output_t *output);
    static bool begin(void *data);
    static void end(void *data, uint64_t);
    static void deliver(void *data, video_data *frame);

    Receiver m_receiver;
    void *m_param;
    OBSOutputAutoRelease m_output;
};

} // namespace fourclip
