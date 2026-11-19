#pragma once

#include "ApiFunctions.h"
#include "InputId.h"

#include <QCoreApplication>
#include <QStringList>
#include <QVariantMap>

#include <functional>
#include <optional>

namespace take {

class InputModel;
class PluginRegistry;

// Ações de plugins pela API (permissão Inputs, como NextItem: mexem no que está no ar):
//   PluginAction&action=<id>   ação de um plugin ativo que ele liberou para a API
//                              (plugin::Action::remote), com os parâmetros que ela declara;
//   HymnNext, HymnStanza&value=2, HymnOpen&number=15...   nomes legíveis para as ações do
//                              plugin Meu Hinário (tabela em hymnFunctions()).
// `input` (opcional) escolhe o input do plugin. Sem ele, PluginAction deixa o plugin escolher
// (o input dele no ar) e as Hymn* usam o input do state.hymnal (o que o app está vendo).
// Plugin desativado (ação que não existe agora): code "not_available". Formato em docs/API.md.
class ApiPluginFunctions
{
    Q_DECLARE_TR_FUNCTIONS(ApiPluginFunctions)

public:
    using Function = std::function<ApiResult(const ApiParams &)>;
    using Register = std::function<void(const QString &name, Function function)>;

    ApiPluginFunctions(PluginRegistry *plugins, const InputModel *inputs);

    void addTo(const Register &add);

private:
    // Uma função do hinário: a ação do plugin, os parâmetros que ela leva (o primeiro é
    // obrigatório quando `required`) e o erro quando o plugin não tem o que fazer.
    struct HymnFunction
    {
        const char *name;
        const char *action;
        QStringList parameters;
        bool required;
        const char *failure; // traduzido em run(); %1 = o primeiro parâmetro
    };

    // O input pedido: id (nullopt se `asked` não aponta para um input) e o texto pedido.
    struct InputChoice
    {
        std::optional<InputId> id;
        QString asked;
    };

    static const QList<HymnFunction> &hymnFunctions();
    ApiResult pluginAction(const ApiParams &params);
    ApiResult hymn(const HymnFunction &function, const ApiParams &params);
    // Roda a ação de um plugin ativo com `forwarded`; `failure` quando ele não tem o que fazer.
    ApiResult run(const QString &actionId, const InputChoice &input, const QVariantMap &forwarded,
                  const QString &failure);
    // NoInput sem o parâmetro.
    InputChoice inputOf(const ApiParams &params) const;
    InputChoice hymnalInputOf(const ApiParams &params) const;

    PluginRegistry *m_plugins = nullptr;
    const InputModel *m_inputs = nullptr;
};

} // namespace take
