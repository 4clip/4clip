#pragma once

// O que o runtime falso do NDI (FakeNdiRuntime.cpp) guarda do último quadro e do último bloco de
// áudio enviados e da recepção (input NDI), lido pelo teste com FakeNdiControl. Tipos C simples: passam pela fronteira da
// biblioteca (extern "C") sem depender do Qt.

#include <cstdint>

namespace fourclip::test {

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
    // Só em BGRA/BGRX, numa amostra de linhas: o maior B, G ou R (0 = quadro preto) e o menor e
    // o maior alfa (BGRA com alfa < 255 = há transparência para a key).
    int maxColor = -1;
    int minAlpha = -1;
    int maxAlpha = -1;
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
    float peak = 0.0f; // o maior valor absoluto do canal esquerdo no bloco
};

// Recepção (input NDI): receivers, o que foi pedido ao criar o último, quadros entregues e
// devolvidos e o último tally.
struct FakeNdiReceive
{
    int receiversCreated = 0;
    int receiversDestroyed = 0;
    int bandwidth = -1; // RecvBandwidth do último receiver
    int color = -1;     // RecvColor do último receiver
    bool allowVideoFields = false;
    int videoCaptured = 0;
    int videoFreed = 0;
    int audioCaptured = 0;
    int audioFreed = 0;
    int metadataFreed = 0;
    int tallyCalls = 0;
    bool tallyProgram = false;
    bool tallyPreview = false;
};

} // namespace fourclip::test
