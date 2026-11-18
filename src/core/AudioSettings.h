#pragma once

#include "AudioMixes.h"

#include <QList>
#include <QString>
#include <QVariantMap>

#include <array>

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
    // Buses auxiliares A–E (mixagens 1–5 da libobs), nesta ordem.
    std::array<AudioBus, AudioMixes::BusCount> buses;
    // Saída dos fones: o dispositivo (vazio: sem fones) e qual mixagem ouvir (Master ou um bus).
    QString headphonesDevice;
    int headphonesMix = AudioMixes::Master;

    bool operator==(const AudioSettings &) const = default;

    // Valores fora da faixa voltam para dentro dela. Fones numa mixagem que não está
    // disponível (bus desligado) voltam ao Master: fones calados com a tela dizendo outra
    // coisa enganam a técnica.
    AudioSettings clamped() const;

    // Bus da mixagem `mix` (1–5). Sem verificação: use AudioMixes::isBus antes.
    const AudioBus &bus(int mix) const { return buses[std::size_t(mix - AudioMixes::FirstBus)]; }
    AudioBus &bus(int mix) { return buses[std::size_t(mix - AudioMixes::FirstBus)]; }
    // O Master sempre; um bus só se estiver ativo.
    bool mixAvailable(int mix) const;
    // Bits das mixagens que podem receber canais: o Master e os buses ativos.
    AudioMixes::Mask availableMixes() const;
    // O que toca em dispositivos: cada bus ativo com saída física e os fones (se a mixagem
    // escolhida para eles estiver disponível). Na ordem dos buses, os fones por último.
    QList<AudioOutputRoute> outputRoutes() const;
    // Onde a libobs monitora de fato. Vazio quando os fones usam o mesmo dispositivo: os dois
    // juntos tocariam os canais duas vezes, com atrasos diferentes (eco). Os fones ganham.
    QString monitoringDevice() const;
    bool monitorSharesHeadphones() const;
    // Dispositivos que estas configurações usam: monitoramento, saídas dos buses ativos e fones.
    QStringList usedDevices() const;

    // Chaves: monitorDevice, syncOffsetMs, mono, referenceDb, buses [{name, active,
    // outputDevice}], headphonesDevice, headphonesMix. Sem buses (preset antigo): todos desligados.
    QVariantMap toMap() const;
    static AudioSettings fromMap(const QVariantMap &map);
};

} // namespace take
