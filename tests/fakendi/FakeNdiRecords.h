#pragma once

// O que o runtime falso do NDI (FakeNdiRuntime.cpp) guarda do último quadro e do último bloco de
// áudio enviados, lido pelo teste com FakeNdiControl. Tipos C simples: passam pela fronteira da
// biblioteca (extern "C") sem depender do Qt.

#include <cstdint>

namespace take::test {

struct FakeNdiVideo
{
    int frames = 0; // quadros recebidos até agora
    int xres = 0;
    int yres = 0;
    std::int32_t fourCc = 0;
    int lineStrideBytes = 0;
    std::int64_t timecode = 0;
    int firstByte = -1;
    int lastByte = -1; // o último byte do quadro (confere a cópia linha a linha)
};

struct FakeNdiAudio
{
    int blocks = 0; // blocos recebidos até agora
    int sampleRate = 0;
    int channels = 0;
    int samples = 0;
    std::int32_t fourCc = 0;
    int channelStrideBytes = 0;
    std::int64_t timecode = 0;
    float firstLeft = 0.0f;
    float firstRight = 0.0f;
};

} // namespace take::test
