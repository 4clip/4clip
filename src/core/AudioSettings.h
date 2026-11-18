#pragma once

#include <QString>
#include <QVariantMap>

namespace take {

// Configurações › Áudio que já chegam ao motor. Fica no preset.
struct AudioSettings
{
    static constexpr int MinSyncOffsetMs = 0;
    static constexpr int MaxSyncOffsetMs = 500;
    static constexpr int MinReferenceDb = -24;
    static constexpr int MaxReferenceDb = -12;
    static constexpr int DefaultReferenceDb = -18; // padrão de broadcast

    // Dispositivo de saída onde a técnica ouve os canais do mixer (id do sistema).
    // Vazio: nenhum (o som só vai para a transmissão e a gravação).
    QString monitorDevice;
    // Atraso dos canais do mixer (mesa, microfone) para alinhar com o vídeo das câmeras.
    int syncOffsetMs = 0;
    // Canais do mixer somados em mono (a mesa manda só um lado do estéreo).
    bool mono = false;
    // Nível alvo: os medidores ficam amarelos acima dele.
    int referenceDb = DefaultReferenceDb;

    bool operator==(const AudioSettings &) const = default;

    // Valores fora da faixa voltam para dentro dela.
    AudioSettings clamped() const;

    // Chaves: monitorDevice, syncOffsetMs, mono, referenceDb.
    QVariantMap toMap() const;
    static AudioSettings fromMap(const QVariantMap &map);
};

} // namespace take
