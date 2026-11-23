#pragma once

#include <QColor>
#include <QString>

#include <array>
#include <optional>

namespace take::placar {

// Os dois lados do jogo. Casa fica à esquerda na barra, no cartão e na janela.
enum class Side { Home, Away };

inline constexpr int SideCount = 2;
inline constexpr int MaxShortNameLength = 4; // sigla: até 4 letras

inline constexpr int sideIndex(Side side)
{
    return side == Side::Home ? 0 : 1;
}

// Chave usada no estado, nas ações e na API: "home" / "away".
QString sideKey(Side side);
std::optional<Side> sideOf(const QString &key);

struct Team
{
    QString name;      // "Mocidade Sede"
    QString shortName; // "SED"
    QColor color;      // dado do jogo (não do tema): vai em hex no estado

    bool operator==(const Team &) const = default;
};

struct TeamScore
{
    int points = 0;   // com sets (vôlei): os pontos do set atual
    int sets = 0;     // sets ganhos (vôlei)
    int shootout = 0; // gols nos pênaltis

    bool operator==(const TeamScore &) const = default;
};

// Placar de um set já fechado (vôlei): "25–20".
struct SetScore
{
    int home = 0;
    int away = 0;

    bool operator==(const SetScore &) const = default;
};

using Teams = std::array<Team, SideCount>;

} // namespace take::placar
