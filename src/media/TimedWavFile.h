#pragma once

#include "AudioRing.h"
#include "AudioTimeline.h"
#include "WavWriter.h"

#include <QString>

#include <vector>

namespace fourclip {

// Um WAV que fica no tempo do relógio do sistema (o WAV do MultiCorder ao lado dos MP4): o som
// chega por push (qualquer thread, sem trava, sem alocar) num AudioRing, e drain(), na thread
// do Qt, passa o anel para o disco. Onde a fonte não tocou, o arquivo ganha silêncio, sempre
// ANTES do som que está esperando no anel: o som que acabou de chegar fica no fim do intervalo,
// não no começo (senão sairia [som][silêncio][resto do som], com o começo adiantado).
class TimedWavFile
{
public:
    TimedWavFile(int sampleRate, quint64 startNs);
    TimedWavFile(const TimedWavFile &) = delete;
    TimedWavFile &operator=(const TimedWavFile &) = delete;

    bool open(const QString &path);
    // Produtor (thread de áudio): quadros planares; right nulo repete o esquerdo.
    void push(const float *left, const float *right, int frames);
    // O silêncio que falta até `nowNs` (acima da tolerância) e depois o que chegou. false: o
    // arquivo falhou (error()).
    bool drain(quint64 nowNs);
    // Grava o que chegou e completa com silêncio até `nowNs` (sem tolerância) e fecha.
    bool finish(quint64 nowNs);

    quint64 framesWritten() const { return m_writer.framesWritten(); }
    // Quadros que o anel descartou desde o começo (a thread do Qt atrasou demais).
    quint64 droppedFrames() const { return m_ring.droppedFrames(); }
    QString error() const { return m_writer.error(); }

private:
    bool writeAvailable(int frames);
    bool writeHeaderEveryFewDrains();

    const int m_sampleRate;
    AudioRing m_ring;
    AudioTimeline m_timeline;
    WavWriter m_writer;
    std::vector<float> m_block; // quadros intercalados lidos do anel, antes do disco
    int m_drainsSinceHeader = 0;
};

} // namespace fourclip
