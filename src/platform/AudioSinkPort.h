#pragma once

#include <QString>

#include <functional>
#include <memory>

namespace fourclip {

class AudioRing;

// Porta de saída de áudio: toca num dispositivo do computador o que chega num AudioRing
// (estéreo, float). App: QtAudioSink (Qt Multimedia); capturas (FOURCLIP_NO_DEVICES): SilentAudioSink;
// testes: uma falsa. Nunca toca som nos alto-falantes de quem roda testes e capturas.
// Chamada só na thread do Qt; quem lê o anel é a thread da placa.
class AudioSinkPort
{
public:
    virtual ~AudioSinkPort() = default;

    // `deviceId` é o id do sistema (o mesmo de Engine::audioOutputDevices). false se o
    // dispositivo não existe agora ou recusou o formato. O anel tem de viver até close().
    virtual bool open(const QString &deviceId, AudioRing *ring, int sampleRate) = 0;
    virtual void close() = 0;
    // false também quando o dispositivo caiu depois de aberto.
    virtual bool isOpen() const = 0;
};

using AudioSinkFactory = std::function<std::unique_ptr<AudioSinkPort>()>;

// Nunca abre: plataformas sem implementação, testes e capturas.
class NullAudioSink final : public AudioSinkPort
{
public:
    bool open(const QString &, AudioRing *, int) override { return false; }
    void close() override {}
    bool isOpen() const override { return false; }
};

// Aceita qualquer saída e não toca nada: capturas e checagens (FOURCLIP_NO_DEVICES), em que a
// tela deve mostrar a saída como se tocasse, sem som e sem aviso de saída calada.
class SilentAudioSink final : public AudioSinkPort
{
public:
    bool open(const QString &, AudioRing *ring, int) override { return m_open = ring != nullptr; }
    void close() override { m_open = false; }
    bool isOpen() const override { return m_open; }

private:
    bool m_open = false;
};

// As do sistema: Qt Multimedia; SilentAudioSink com FOURCLIP_NO_DEVICES.
AudioSinkFactory systemAudioSinks();

} // namespace fourclip
