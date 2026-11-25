#pragma once

#include "Sport.h"
#include "SportRules.h"

#include <QString>

namespace fourclip::placar {

// Nome do período no idioma atual (contexto de tradução "Placar"): o longo para a tela cheia, o
// cartão, a aba e a API ("2º tempo", "3º quarto", "Pênaltis") e o curto da barra ("2T", "Q3",
// "PEN"). Um texto inteiro por período (e não "%1º"), para cada idioma escrever o ordinal dele.
namespace PeriodTexts {

QString label(Sport sport, const Period &period);
QString shortLabel(Sport sport, const Period &period);

} // namespace PeriodTexts

} // namespace fourclip::placar
