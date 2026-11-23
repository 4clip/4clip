#pragma once

#include "InputId.h"
#include "Project.h"

#include <QList>
#include <QString>
#include <QVariantMap>

#include <functional>

namespace take {

// Um input do modelo de preset que um plugin pode ocupar no lugar do substituto feito pelo
// core (o título "Placar" do modelo esportivo vira o input Placar do plugin). O core só guarda
// os ids do plugin e do tipo como texto, como os `pluginAction` dos atalhos: não depende do
// plugin nem sabe se ele está instalado.
struct TemplatePluginSlot
{
    InputId placeholder = NoInput; // o input do modelo que sai (mantém id, nome, abas e posição)
    QString plugin;                // id do manifesto, ex.: "app.take.placar"
    QString type;                  // tipo de input do plugin, ex.: "scoreboard"
    QString detail;                // linha secundária do cartão, como a do "Adicionar input"
    QVariantMap state;             // vazio: o plugin usa os padrões dele
};

namespace TemplatePluginSlots {

// O plugin está ativo agora? (o App liga ao registro de plugins).
using IsActive = std::function<bool(const QString &pluginId)>;

// Troca cada substituto pelo input do plugin quando `isActive(plugin)`: mantém id, nome, abas,
// posição na grade e as abas do painel; o resto do projeto não muda. Vaga de plugin inativo,
// `isActive` vazio ou substituto que não existe: nada muda.
void apply(Project &project, const QList<TemplatePluginSlot> &pluginSlots, const IsActive &isActive);

} // namespace TemplatePluginSlots
} // namespace take
