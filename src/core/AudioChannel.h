#pragma once

#include "AudioMixes.h"

#include <QList>
#include <QString>

namespace fourclip {

// Id estável de um canal do mixer: não muda quando outro canal é removido ou volta pelo
// "Desfazer" (o índice da linha muda). Motor, roteamento e API falam por ele.
using AudioChannelId = int;
inline constexpr AudioChannelId NoAudioChannel = -1;

// Canais com fonte no mixer, sem contar o Master.
inline constexpr int MaxAudioChannels = 16;

// Aparelho que segue a entrada escolhida no sistema.
inline const QString DefaultAudioDevice = QStringLiteral("default");

struct AudioChannel
{
    QString name;
    double volumeDb = 0.0;
    bool muted = false;
    // Para onde o canal vai: Master e buses A–E (AudioMixes). Só o Master por padrão.
    AudioMixes::Mask mixes = AudioMixes::MasterOnly;
    // Dispositivo de entrada (id do sistema, ou "default" para o padrão). Vazio: canal sem fonte.
    QString device;
    // O Master não tem fonte própria: o volume e o mudo dele valem para todos os canais.
    bool master = false;
    // Por último: os modelos e o projeto de demonstração criam canais sem id (posicionais).
    AudioChannelId id = NoAudioChannel;
};

namespace AudioChannels {

// Dá id aos canais que não têm (presets antigos, modelos): o próximo livre, na ordem.
void assignMissingIds(QList<AudioChannel> &channels);
// O maior id da lista mais um (0 numa lista sem ids).
AudioChannelId nextId(const QList<AudioChannel> &channels);
// Quantos canais têm fonte (todos menos o Master).
int sourceCount(const QList<AudioChannel> &channels);

} // namespace AudioChannels

} // namespace fourclip
