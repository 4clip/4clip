#pragma once

#include "Engine.h"

#include <QHash>
#include <QList>

namespace fourclip {

// Medidores por input no motor simulado: um passeio aleatório, como os canais do mixer, para
// os inputs pedidos que podem ter som (InputKind::hasAudio); os outros saem em silêncio, sem
// som. Ids que o motor não conhece não aparecem. O mudo do input continua medindo.
class SimulatedInputMeters
{
public:
    void track(const Input &input);
    void forget(InputId input);
    void clear();
    void setInputs(const QList<InputId> &inputs);
    bool isEmpty() const { return m_requested.isEmpty(); }
    // Um lote com cada input pedido e conhecido.
    QList<InputAudioLevel> tick();

private:
    struct Level
    {
        double left = AudioVolume::MinDb;
        double right = AudioVolume::MinDb;
    };

    InputAudioLevel next(InputId input);

    QHash<InputId, bool> m_hasAudio; // inputs conhecidos e se podem ter som
    QHash<InputId, Level> m_levels;
    QList<InputId> m_requested;
};

} // namespace fourclip
