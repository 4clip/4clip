#pragma once

#include "SportRules.h"

namespace fourclip::placar {

// Para onde vão "Próximo período" e "Período anterior" na lista de períodos de um esporte.
// Na sequência regular (com os intervalos), prorrogação e pênaltis ficam de fora: só se entra
// neles pelo "Ir para"; quem já está num deles anda dentro deles. Sem regra de pontos (o fechar
// do set do vôlei é do Match).
namespace MatchPeriods {

int next(const QList<Period> &periods, int index);     // -1: não há (Fim de jogo)
int previous(const QList<Period> &periods, int index); // -1: não há (primeiro período)
int endIndex(const QList<Period> &periods);

} // namespace MatchPeriods

} // namespace fourclip::placar
