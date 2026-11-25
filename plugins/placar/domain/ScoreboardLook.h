#pragma once

#include <QString>
#include <QVariantMap>

#include <optional>

namespace fourclip::placar {

// O que cada input Placar mostra: barra no topo (transparente, para overlay) ou tela cheia
// (opaca, para intervalo e fim de jogo), e o canto da barra. Todos mostram o mesmo jogo.
struct ScoreboardLook
{
    enum class Layout { Bar, FullScreen };          // "bar", "full"
    enum class Corner { TopLeft, TopCenter, TopRight }; // "topLeft", "topCenter", "topRight"

    Layout layout = Layout::Bar;
    Corner corner = Corner::TopLeft;

    // Chaves "layout" e "corner" (as mesmas do estado do input).
    QVariantMap toMap() const;
    static ScoreboardLook fromMap(const QVariantMap &map); // chave desconhecida: padrão

    static QString layoutKey(Layout value);
    static std::optional<Layout> layoutOf(const QString &text);
    static QString cornerKey(Corner value);
    static std::optional<Corner> cornerOf(const QString &text);

    bool operator==(const ScoreboardLook &) const = default;
};

} // namespace fourclip::placar
