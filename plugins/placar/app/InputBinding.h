#pragma once

#include "GameSetup.h"
#include "MatchTypes.h"
#include "PluginTypes.h"
#include "ScoreboardLook.h"

#include <QHash>
#include <QList>
#include <QVariantMap>

#include <optional>

namespace fourclip::placar {

// O jogo que o formulário "Adicionar input" escolheu (settings.state: `setup`, `home`, `away`).
// Só vale para o primeiro Placar do preset; com jogo já existente o input só escolhe o visual.
// Nome ou sigla vazios ficam vazios aqui: quem cria o jogo põe os padrões traduzidos.
struct DraftGame
{
    GameSetup setup;
    Teams teams;

    static std::optional<DraftGame> fromState(const QVariantMap &state); // sem `setup`: nullopt
    static Team teamOf(const QVariantMap &map);                           // {name, short, color}
};

// O estado de um input Placar no preset (docs/plugins/PLACAR.md, seção 6.1):
// {version, match: "main", layout, corner, game: {…}}. `game` é repetido em todos os inputs do
// jogo (apagar um input não perde o jogo); o rascunho do formulário sai no primeiro toState.
struct InputBinding
{
    static constexpr int Version = 1;
    static inline const QString MainMatch = QStringLiteral("main");

    ScoreboardLook look;
    QVariantMap game;               // o último jogo gravado neste input; vazio se nenhum
    std::optional<DraftGame> draft; // só no input recém-criado pelo formulário

    static InputBinding fromState(const QVariantMap &state);
    QVariantMap toState(const QVariantMap &currentGame) const;
};

// Os inputs Placar do preset, na ordem da grade, com o visual de cada um e o jogo que guardam.
class InputBindings
{
public:
    // Refaz a partir dos inputs do plugin; devolve os que saíram.
    QList<InputId> reset(const QList<plugin::InputRef> &refs);

    bool isEmpty() const { return m_order.isEmpty(); }
    bool contains(InputId input) const { return m_bindings.contains(input); }
    const QList<InputId> &order() const { return m_order; }
    InputId first() const { return m_order.value(0, NoInput); }
    const InputBinding &binding(InputId input) const;
    ScoreboardLook lookOf(InputId input) const;
    void setLook(InputId input, const ScoreboardLook &look);

    // O `game` de maior `revision` entre os inputs (empate: o primeiro da grade); vazio se nenhum.
    QVariantMap newestGame() const;
    // Algum input guarda o jogo `uid`.
    bool carriesGame(const QString &uid) const;
    // O rascunho do primeiro input da grade que tem um.
    std::optional<DraftGame> firstDraft() const;

private:
    QList<InputId> m_order;
    QHash<InputId, InputBinding> m_bindings;
};

} // namespace fourclip::placar
