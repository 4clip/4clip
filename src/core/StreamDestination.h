#pragma once

#include "AudioMixes.h"

#include <QString>
#include <QVariantMap>

namespace fourclip {

// Um destino de transmissão (YouTube, Facebook, servidor RTMP próprio).
// A chave de transmissão NÃO fica aqui nem no preset: ela é segredo e vai para o cofre do
// sistema (SecretStore), indexada pelo `id` do destino.
struct StreamDestination
{
    enum class Service { YouTube, Facebook, Custom };
    enum class Quality { High, Medium, Economy };
    enum class Encoder { Hardware, Software };

    struct Profile
    {
        int width = 0;
        int height = 0;
        int videoKbps = 0;
    };

    static constexpr int DefaultAudioKbps = 160;
    static constexpr int MaxWatchUrlLength = 2048;

    QString id; // estável; chave do segredo no cofre
    bool enabled = true;
    Service service = Service::YouTube;
    QString server; // só para Custom; os outros serviços têm servidor fixo
    Quality quality = Quality::High;
    Encoder encoder = Encoder::Hardware;
    int audioKbps = DefaultAudioKbps;
    // Mixagem que vai ao ar: Master ou bus A–E (1–5). Bus desligado na hora de transmitir vira
    // o Master (AudioSettings::effectiveMix).
    int audioMix = AudioMixes::Master;
    // Endereço público onde o vídeo aparece (página do canal, player). Opcional; só http/https.
    // O 4clip transmite por RTMP e não descobre isso sozinho: vai em `watch_url` de stream.started.
    QString watchUrl;

    bool operator==(const StreamDestination &) const = default;

    // Servidor RTMP de fato usado (o fixo do serviço, ou `server` no personalizado).
    QString effectiveServer() const;
    Profile profile() const;
    // Vídeo + áudio, em Mbps (para somar o uso de internet).
    double megabits() const;
    // Vazio se dá para transmitir; senão, o motivo para o operador.
    QString problem(bool hasKey) const;

    // Endereço público aceito (http/https, com host, até MaxWatchUrlLength), sem espaços em
    // volta. Vazio se `text` não serve.
    static QString cleanWatchUrl(const QString &text);

    // Chaves: id, enabled, service ("youtube" | "facebook" | "custom"), server,
    // quality ("high" | "medium" | "economy"), encoder ("hardware" | "software"), audioKbps,
    // audioMix (0 = Master, 1–5 = buses A–E), watchUrl. Um watchUrl que não é http/https é lido
    // como vazio; audioMix ausente (preset antigo) ou inválido é o Master.
    QVariantMap toMap() const;
    static StreamDestination fromMap(const QVariantMap &map);
};

} // namespace fourclip
