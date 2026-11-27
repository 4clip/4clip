#pragma once

#include "InputId.h"

#include <QList>
#include <QString>

namespace fourclip {

// Ações e passos dos plugins, como os controladores do switcher (atalhos, gatilhos) os veem.
// Implementado pelo PluginRegistry; os controladores não conhecem plugin nenhum.
class PluginActions
{
public:
    struct Info
    {
        QString id;    // "meuhinario.next"
        QString label; // "Meu Hinário › Próxima tela"
    };

    virtual ~PluginActions() = default;

    // Ações dos plugins ativos, para a escolha de função.
    virtual QList<Info> actionList() const = 0;
    // Rótulo de uma ação (o id se o plugin não está ativo).
    virtual QString actionLabel(const QString &actionId) const = 0;
    // `input` = NoInput: o input do plugin que está no ar. false se não havia o que fazer.
    virtual bool runAction(const QString &actionId, InputId input) = 0;
    // Próxima (+1) / anterior (-1) num input de plugin (setas → / ←). false se o input não é
    // de plugin ou o tipo não tem próxima/anterior.
    virtual bool step(InputId input, int delta) = 0;
    // Volta ao começo de um input de plugin (botão Reiniciar, FirstItem). false se o input não é
    // de plugin ou o tipo não declara InputType::firstAction.
    virtual bool first(InputId input) = 0;
};

} // namespace fourclip
