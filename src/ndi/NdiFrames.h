#pragma once

// Quadros do lado do 4clip, entre a libobs (ObsNdiVideoFeed, ObsNdiAudioFeed) e o NdiSendWorker.
// Sem libobs e sem Qt: o worker e os testes dele não dependem do motor.

#include "NdiAbi.h"

#include <cstddef>
#include <cstdint>

namespace fourclip {

inline constexpr int NdiAudioChannels = 2; // o Master do 4clip é estéreo
inline constexpr std::int64_t NdiTimecodeUnitNs = 100; // o timecode do NDI conta de 100 em 100 ns

// O vídeo que uma saída NDI manda: tamanho, formato de pixel na rede e quadros por segundo.
struct NdiVideoFormat
{
    int width = 0;
    int height = 0;
    ndi::VideoFourCc fourCc = ndi::FourCcUyvy;
    int frameRateN = 0;
    int frameRateD = 1;

    // UYVY usa 2 bytes por pixel; BGRA e BGRX, 4.
    int bytesPerPixel() const { return fourCc == ndi::FourCcUyvy ? 2 : 4; }
    int lineBytes() const { return width * bytesPerPixel(); }
    std::size_t frameBytes() const { return std::size_t(lineBytes()) * std::size_t(height); }
    bool valid() const { return width > 0 && height > 0 && frameRateN > 0 && frameRateD > 0; }

    bool operator==(const NdiVideoFormat &) const = default;
};

// Um quadro entregue pela libobs (só um plano: UYVY e BGRA são empacotados). `lineBytes` é o
// linesize da libobs, que pode ter sobra no fim de cada linha. Os dados valem só durante a
// chamada: o worker copia.
struct NdiVideoPicture
{
    const std::uint8_t *data = nullptr;
    int lineBytes = 0;
    int width = 0;
    int height = 0;
    std::int64_t timestampNs = 0; // relógio da libobs (os_gettime_ns)
};

// Um bloco de áudio float planar estéreo, como a libobs entrega (1024 amostras por bloco).
struct NdiAudioBlock
{
    const float *planes[NdiAudioChannels] = {nullptr, nullptr};
    int frames = 0;
    std::int64_t timestampNs = 0; // mesmo relógio do vídeo: o receptor alinha os dois
};

inline std::int64_t ndiTimecode(std::int64_t timestampNs)
{
    return timestampNs / NdiTimecodeUnitNs;
}

} // namespace fourclip
