#pragma once

#include "AudioSinkPort.h"

#include <memory>

class QAudioDevice;
class QAudioFormat;
class QAudioSink;

namespace fourclip {

class AudioRingReader;

// Saída de áudio pelo Qt Multimedia (no macOS, CoreAudio). O QAudioSink usa a API de callback:
// a função roda na thread de tempo real da placa e lê o anel direto (AudioRingReader), sem
// passar pela thread da interface. Uma travada da interface não corta o som.
// O modo "pull" com QIODevice não serve: o Qt chama readData na thread do app.
class QtAudioSink final : public AudioSinkPort
{
public:
    QtAudioSink();
    ~QtAudioSink() override;

    bool open(const QString &deviceId, AudioRing *ring, int sampleRate) override;
    void close() override;
    bool isOpen() const override;

private:
    void start(const QAudioDevice &device, const QAudioFormat &format, AudioRing &ring);

    // A ordem importa: a placa para (m_sink sai antes) e só então o leitor some.
    std::unique_ptr<AudioRingReader> m_reader;
    std::unique_ptr<QAudioSink> m_sink;
};

} // namespace fourclip
