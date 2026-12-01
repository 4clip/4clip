#pragma once

#include <QList>
#include <QString>
#include <QStringList>
#include <QtGlobal>

namespace fourclip {

// Mixagens de áudio do 4clip. A libobs mistura até 6 saídas (MAX_AUDIO_MIXES): a 0 é o Master
// (padrão da transmissão e da gravação; o loudness mede só ela) e as 1–5 são os buses
// auxiliares A–E, que um destino ou a gravação também podem escolher. O mockup mostra
// A–G, mas F e G não existiriam de verdade no motor.
namespace AudioMixes {

inline constexpr int Count = 6;
inline constexpr int BusCount = Count - 1;
inline constexpr int Master = 0;
inline constexpr int FirstBus = 1;

// Bits de roteamento de um canal: bit 0 = Master, bit n = mixagem n.
using Mask = quint8;
inline constexpr Mask MasterOnly = 0x1;
inline constexpr Mask All = (1u << Count) - 1u;

constexpr Mask bit(int mix)
{
    return Mask(1u << mix);
}

constexpr bool isValid(int mix)
{
    return mix >= Master && mix < Count;
}

constexpr bool isBus(int mix)
{
    return mix >= FirstBus && mix < Count;
}

// "M" para o Master, "A".."E" para os buses (nomes do vMix na API e no mixer).
QString letter(int mix);
// Aceita "M", "Master" e "A".."E", sem diferenciar maiúsculas; -1 se não reconhece.
int fromLetter(const QString &text);
// Letras dos bits ligados, na ordem M, A..E.
QStringList letters(Mask mask);
// Bits das letras conhecidas (as outras são ignoradas).
Mask fromLetters(const QStringList &letters);

} // namespace AudioMixes

// Volume no estilo do vMix (0–100) ↔ dB do fader. 100 é o nível original (0 dB), 50 é cerca de
// -6 dB (metade da amplitude) e 0 é o mínimo do fader.
namespace AudioVolume {

inline constexpr double MinDb = -60.0;
inline constexpr double MaxDb = 10.0;
inline constexpr double MaxPercent = 100.0;

double dbFromPercent(double percent);
// Arredondado; acima de 0 dB fica em 100 (o fader passa de 0 dB, a escala do vMix não).
int percentFromDb(double db);
// Nível de medidor em degraus de 0,5 dB (menos de meio pixel na barra), com MinDb no silêncio e
// no inválido: ruído de fundo variando centésimos de dB não acorda a interface a cada lote.
double meterStep(double db);

} // namespace AudioVolume

// Taxas de amostragem que o 4clip oferece (Configurações › Áudio). 48 kHz é o padrão de vídeo.
inline constexpr int DefaultAudioSampleRate = 48000;
inline constexpr int CdAudioSampleRate = 44100;

constexpr bool isSupportedSampleRate(int hz)
{
    return hz == DefaultAudioSampleRate || hz == CdAudioSampleRate;
}

// Um bus auxiliar (A–E) nas Configurações › Áudio. Fica no preset.
struct AudioBus
{
    QString name;         // vazio: a tela mostra "Bus A"
    bool active = false;  // desligado: nenhum canal chega a ele e ele não toca em lugar nenhum
    QString outputDevice; // saída de áudio do computador (id do sistema); vazio: uso interno

    bool operator==(const AudioBus &) const = default;
};

// Uma mixagem tocando num dispositivo de saída (bus com saída física, fones).
struct AudioOutputRoute
{
    int mix = AudioMixes::Master;
    QString device;

    bool operator==(const AudioOutputRoute &) const = default;
};

} // namespace fourclip
