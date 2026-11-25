#pragma once

#include "Project.h"

#include <QString>

#include <functional>

namespace fourclip {

class ObsProgramEncoders;
class ObsReplayBuffer;
class ObsRuntime;

// Troca o formato do vídeo da libobs (obs_reset_video) com as travas do 4clip. Gravação,
// transmissão e MultiCorder ligados recusam (o arquivo ou a transmissão seriam cortados). Só o
// replay ligado não recusa: ele para, o vídeo troca e ele volta (perde os segundos guardados),
// porque a libobs não refaz o vídeo com um encoder ativo.
class ObsVideoReset
{
public:
    struct Parts
    {
        ObsRuntime &runtime;
        ObsReplayBuffer &replay;
        ObsProgramEncoders &encoders;
        std::function<bool()> outputsActive; // gravação, transmissão ou MultiCorder no ar
    };

    explicit ObsVideoReset(Parts parts);

    // true se `format` ficou valendo (`current` passa a ser ele). Na recusa, `current`
    // continua (refeito, se a libobs chegou a desmontar o vídeo) e o motivo vai em `error`.
    bool apply(const VideoFormat &format, VideoFormat *current, QString *error);
    // Algo além do replay segura o vídeo (as mesmas travas de apply).
    bool locked() const;

private:
    bool reset(const VideoFormat &format, const VideoFormat &current, QString *error);
    void restore(const VideoFormat &current);

    Parts m_parts;
};

} // namespace fourclip
