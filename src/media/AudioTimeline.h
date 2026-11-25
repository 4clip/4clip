#pragma once

#include <QtGlobal>

namespace fourclip {

// Relógio de um arquivo de áudio que precisa ficar no tempo dos outros (o WAV do MultiCorder ao
// lado dos MP4): compara os quadros já gravados com os que o relógio do sistema diz que deveriam
// existir desde o começo. Onde a fonte não tocou (mídia parada, antes do primeiro som), o
// arquivo ganha silêncio. Atrasos curtos (o som chega em blocos) ficam abaixo da tolerância e
// não viram silêncio; a deriva pequena entre os relógios não é corrigida.
class AudioTimeline
{
public:
    static constexpr quint64 NanosecondsPerSecond = 1'000'000'000ULL;

    AudioTimeline(int sampleRate, quint64 startNs, quint64 toleranceFrames);

    // Quadros que o arquivo deveria ter em `nowNs`.
    quint64 expectedFrames(quint64 nowNs) const;
    // Quadros que faltam para alcançar `nowNs` (0 se o arquivo já chegou ou passou).
    quint64 missingFrames(quint64 nowNs, quint64 framesWritten) const;
    // Silêncio a gravar antes do próximo som: o que falta, se passar da tolerância; senão 0.
    quint64 silenceBefore(quint64 nowNs, quint64 framesWritten) const;

private:
    quint64 m_sampleRate;
    quint64 m_startNs;
    quint64 m_toleranceFrames;
};

} // namespace fourclip
