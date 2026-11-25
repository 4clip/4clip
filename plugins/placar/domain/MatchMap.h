#pragma once

#include "Match.h"

#include <QVariantMap>

namespace fourclip::placar {

// Relógio como foi gravado: `ms` é o tempo mostrado no instante da gravação e `savedAtMs` a hora
// do relógio do sistema (época em ms), só para a retomada decidir o que oferecer.
struct SavedClock
{
    qint64 ms = 0;
    bool running = false;
    qint64 savedAtMs = 0;
};

// Match ↔ QVariantMap (o `game` do estado de cada input, docs/plugins/PLACAR.md, seção 6.1).
// Serialização separada das regras. Valores inválidos (preset editado à mão) voltam ao padrão
// sem derrubar nada. O jogo lido volta sempre com o relógio **parado** no tempo gravado: se ele
// estava correndo, quem abre decide (savedClock) o que oferecer ao operador.
class MatchMap
{
public:
    static constexpr int Version = 1;

    static QVariantMap toMap(const Match &match, qint64 nowMs, qint64 wallMs);
    static Match fromMap(const QVariantMap &map);
    static SavedClock savedClock(const QVariantMap &map);

private:
    static QVariantMap teamMap(const Match &match, Side side);
    static Team teamOf(const QVariantMap &map);
    static TeamScore scoreOf(const QVariantMap &map);
    static QVariantList setsMap(const QList<SetScore> &sets);
    static QList<SetScore> setsOf(const QVariantList &list, int max);
    static void restoreProgress(Match &match, const QVariantMap &map);
};

} // namespace fourclip::placar
