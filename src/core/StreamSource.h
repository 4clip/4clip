#pragma once

#include <QString>

#include <array>
#include <QVariantMap>

namespace fourclip {

// Configuração de um input Stream (SRT, RTMP, HLS...), guardada em Input::settings:
//   "url", "srtMode" (caller | listener), "latencyMs", "reconnect", "retrySec", "buffering"
//   (lowLatency | stable), "receiveAudio" (som do stream; ausente = ligado, como nos presets
//   antigos) e "secretId" (a chave da senha do SRT no SecretStore). A senha nunca
//   vai ao preset: ela fica em Input::secret, lida do cofre ao abrir (InputSecrets).
struct StreamSource
{
    enum class SrtMode { Caller, Listener };
    enum class Buffering { LowLatency, Stable };

    static constexpr int DefaultLatencyMs = 200;
    static constexpr int MinLatencyMs = 20;
    static constexpr int MaxLatencyMs = 8000;
    static constexpr int DefaultListenerPort = 9000;
    // "Tentar de novo a cada" (AddNetwork): os intervalos que o formulário oferece.
    static constexpr int DefaultRetrySec = 2;
    static constexpr std::array<int, 4> RetryChoicesSec{2, 5, 10, 30};

    QString url;
    SrtMode srtMode = SrtMode::Listener; // receber de outra igreja ou de um celular é o caso comum
    int latencyMs = DefaultLatencyMs;
    bool reconnect = true;
    int retrySec = DefaultRetrySec;
    Buffering buffering = Buffering::Stable;
    bool receiveAudio = true; // "Receber o áudio do stream"; desligado, só a imagem
    QString secretId;

    // SRT listener na porta padrão: o que o formulário mostra ao escolher o tipo.
    static StreamSource listenerDefault();
    // Lido do preset: latência e intervalo fora dos limites (preset editado à mão) voltam aos
    // limites, em vez de chegarem ao motor.
    static StreamSource fromSettings(const QVariantMap &settings);
    QVariantMap toSettings() const;
    // Endereço colado inteiro (aba de URL): um srt:// com servidor vira caller, sem servidor
    // vira listener; os outros protocolos só trocam o endereço.
    void setPastedUrl(const QString &pasted);

    // As settings que decidem a conexão: tudo menos "receiveAudio", que o motor aplica na fonte
    // já aberta (ligar ou desligar o som não reconecta o stream).
    static QVariantMap connectionSettings(QVariantMap settings);
    // Se o "Receber o áudio do stream" mudou entre duas settings de input Stream.
    static bool receiveAudioChanged(const QVariantMap &before, const QVariantMap &after);

    bool operator==(const StreamSource &) const = default;
};

} // namespace fourclip
