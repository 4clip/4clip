#pragma once

#include <QtGlobal>

#include <atomic>
#include <vector>

namespace fourclip {

// Anel de áudio estéreo (float) entre duas threads: a do motor escreve (a thread de áudio da
// libobs) e a da placa lê (Qt Multimedia). Um produtor e um consumidor, sem trava e sem alocar
// depois do construtor. Se quem lê atrasar, o que não cabe é descartado: a thread de áudio da
// libobs nunca espera.
class AudioRing
{
public:
    static constexpr int Channels = 2;

    explicit AudioRing(int capacityFrames);
    AudioRing(const AudioRing &) = delete;
    AudioRing &operator=(const AudioRing &) = delete;

    // Produtor: copia `frames` quadros planares (right nulo: mono, repete o esquerdo). Devolve
    // quantos couberam; o resto conta em droppedFrames.
    int write(const float *left, const float *right, int frames);
    // Consumidor: até `frames` quadros intercalados (L R L R...). Devolve quantos leu.
    int read(float *interleaved, int frames);
    // Consumidor: o quadro `offset` à frente da leitura (0 = o próximo), sem consumir; dois
    // floats (L R). `offset` tem de ser menor que available().
    const float *peek(int offset) const;
    // Consumidor: consome `frames` quadros sem copiar (até available()).
    void skip(int frames);
    // Consumidor: joga fora o que está guardado (ao reabrir a saída, sem o atraso acumulado).
    void discard();

    int capacity() const { return int(m_capacity); }
    int available() const;
    quint64 droppedFrames() const { return m_dropped.load(std::memory_order_relaxed); }

private:
    std::vector<float> m_samples;
    const quint64 m_capacity;
    std::atomic<quint64> m_written{0}; // quadros escritos desde o início
    std::atomic<quint64> m_read{0};    // quadros lidos desde o início
    std::atomic<quint64> m_dropped{0};
};

} // namespace fourclip
