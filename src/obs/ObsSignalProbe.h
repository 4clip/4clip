#pragma once

#include <obs.h>

#include <cstdint>
#include <optional>

namespace fourclip {

// Filtro privado do 4clip que só conta os quadros de vídeo e os blocos de som que passam por uma
// fonte (sem mexer neles): é como o motor sabe se um input Stream ou NDI está recebendo. Fica no
// fim da cadeia de filtros da fonte (ffmpeg_source do stream, fourclip_ndi_source do NDI); a
// contagem é lida na thread do Qt (atômica).
class ObsSignalProbe
{
public:
    static constexpr const char *FilterName = "4clip · sinal";

    // Põe o contador na fonte (registra o tipo de filtro na primeira vez).
    static void attach(obs_source_t *source);
    // Quadros e blocos de som contados até agora, ou nada se a fonte não tem o contador.
    static std::optional<uint64_t> frames(obs_source_t *source);

private:
    static void registerType();
};

} // namespace fourclip
