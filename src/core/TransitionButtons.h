#pragma once

#include "Transition.h"

#include <QStringList>
#include <QVariantList>

#include <array>
#include <optional>

namespace fourclip {

// Os botões de transição do painel, como no vMix (Transition 1–4). Gravados no preset.
inline constexpr int TransitionButtonCount = 4;
using TransitionButtons = std::array<TransitionSpec, TransitionButtonCount>;

namespace TransitionButtonList {

// Os de fábrica (e de preset antigo): Fade 500, Merge 1000, Wipe 800 da esquerda para a
// direita, Stinger 1200 sem vídeo.
TransitionButtons defaults();

// Nome exibido de cada botão: o nome do tipo; tipos repetidos são numerados na ordem dos
// botões ("Stinger 1", "Stinger 2").
QStringList names(const TransitionButtons &buttons);

// Índice do botão com esse nome (sem diferenciar maiúsculas). Também aceita o nome do tipo
// quando os botões dele estão numerados ("Stinger" = o primeiro Stinger): atalhos e chamadas
// da API gravados antes da numeração continuam valendo.
std::optional<int> indexNamed(const TransitionButtons &buttons, const QString &name);

// O `ordinal`-ésimo (1…) botão do tipo `kind` (Stinger1..4 do vMix).
std::optional<int> indexOfKind(const TransitionButtons &buttons, TransitionKind kind, int ordinal);

// Lista de mapas no formato de TransitionSpec::toMap. Lista curta ou ausente: os botões que
// faltam ficam com o de fábrica da mesma posição; itens além do quarto são ignorados.
QVariantList toList(const TransitionButtons &buttons);
TransitionButtons fromList(const QVariantList &list);

} // namespace TransitionButtonList
} // namespace fourclip
