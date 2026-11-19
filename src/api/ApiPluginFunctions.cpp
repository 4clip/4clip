#include "ApiPluginFunctions.h"

#include "ApiInputs.h"
#include "InputModel.h"
#include "PluginRegistry.h"

namespace take {

namespace {

const QString ActionKey = QStringLiteral("action");
const QString InputKey = QStringLiteral("input");
const QString ValueKey = QStringLiteral("value");
const QString NumberKey = QStringLiteral("number");
const QString HymnalKey = QStringLiteral("hymnal");
const QString HymnalStateKey = QStringLiteral("hymnal"); // state.hymnal, do Meu Hinário
const QString StateInputKey = QStringLiteral("input");

} // namespace

ApiPluginFunctions::ApiPluginFunctions(PluginRegistry *plugins, const InputModel *inputs)
    : m_plugins(plugins)
    , m_inputs(inputs)
{
    Q_ASSERT(plugins && inputs);
}

void ApiPluginFunctions::addTo(const Register &add)
{
    add(QStringLiteral("PluginAction"), [this](const ApiParams &params) { return pluginAction(params); });
    for (const HymnFunction &function : hymnFunctions()) {
        add(QString::fromLatin1(function.name),
            [this, &function](const ApiParams &params) { return hymn(function, params); });
    }
}

// Ações do plugin Meu Hinário (plugins/meuhinario/app/Actions.h). Tabela: função nova do
// hinário é uma linha a mais.
const QList<ApiPluginFunctions::HymnFunction> &ApiPluginFunctions::hymnFunctions()
{
    const QStringList hymnParams{NumberKey, HymnalKey};
    static const QList<HymnFunction> table{
        {"HymnNext", "meuhinario.next", {}, false,
         QT_TRANSLATE_NOOP("ApiPluginFunctions", "Nada a fazer: sem hino no Hinário ou já na última tela.")},
        {"HymnPrevious", "meuhinario.previous", {}, false,
         QT_TRANSLATE_NOOP("ApiPluginFunctions", "Nada a fazer: sem hino no Hinário ou já na primeira tela.")},
        {"HymnFirst", "meuhinario.first", {}, false, QT_TRANSLATE_NOOP("ApiPluginFunctions", "Sem input Hinário no preset.")},
        {"HymnStanza", "meuhinario.stanza", {ValueKey}, true,
         QT_TRANSLATE_NOOP("ApiPluginFunctions", "Estrofe não encontrada no hino atual: %1")},
        {"HymnShow", "meuhinario.present", {}, false, QT_TRANSLATE_NOOP("ApiPluginFunctions", "Sem input Hinário no preset.")},
        {"HymnHide", "meuhinario.stop", {}, false, QT_TRANSLATE_NOOP("ApiPluginFunctions", "Sem input Hinário no preset.")},
        {"HymnToggle", "meuhinario.toggle", {}, false, QT_TRANSLATE_NOOP("ApiPluginFunctions", "Sem input Hinário no preset.")},
        {"HymnOpen", "meuhinario.open", hymnParams, true,
         QT_TRANSLATE_NOOP("ApiPluginFunctions",
                           "Hino %1 não encontrado no Meu Hinário deste computador, ou não há input Hinário no preset.")},
        {"HymnQueueAdd", "meuhinario.queueAdd", hymnParams, true,
         QT_TRANSLATE_NOOP("ApiPluginFunctions",
                           "Hino %1 não encontrado no Meu Hinário deste computador, ou não há input Hinário no preset.")},
        {"HymnQueueNext", "meuhinario.nextHymn", {}, false,
         QT_TRANSLATE_NOOP("ApiPluginFunctions", "Não há próximo hino na fila.")},
        {"HymnQueuePrevious", "meuhinario.previousHymn", {}, false,
         QT_TRANSLATE_NOOP("ApiPluginFunctions", "Não há hino anterior na fila.")},
    };
    return table;
}

// Só os parâmetros que a ação declara vão ao plugin; os outros são ignorados.
ApiResult ApiPluginFunctions::pluginAction(const ApiParams &params)
{
    const QString action = params.value(ActionKey).trimmed();
    if (action.isEmpty())
        return ApiResult::failure(tr("Esta função precisa do parâmetro action (ex.: meuhinario.next)."));
    QVariantMap forwarded;
    for (const QString &key : m_plugins->action(action).value_or(plugin::Action{}).parameters) {
        if (!params.value(key).trimmed().isEmpty())
            forwarded.insert(key, params.value(key).trimmed());
    }
    return run(action, inputOf(params), forwarded, tr("O plugin não executou %1: nada a fazer agora.").arg(action));
}

ApiResult ApiPluginFunctions::hymn(const HymnFunction &function, const ApiParams &params)
{
    const QString action = QString::fromLatin1(function.action);
    if (!m_plugins->hasAction(action))
        return ApiResult::notAvailable(tr("O plugin Meu Hinário está desativado (Configurações › Plugins)."));
    const QString first = function.parameters.value(0);
    const QString firstValue = params.value(first).trimmed();
    if (function.required && firstValue.isEmpty())
        return ApiResult::failure(tr("Esta função precisa do parâmetro %1.").arg(first));
    QVariantMap forwarded;
    for (const QString &key : function.parameters) {
        if (!params.value(key).trimmed().isEmpty())
            forwarded.insert(key, params.value(key).trimmed());
    }
    QString failure = tr(function.failure);
    if (failure.contains(QLatin1String("%1")))
        failure = failure.arg(firstValue);
    return run(action, hymnalInputOf(params), forwarded, failure);
}

ApiResult ApiPluginFunctions::run(const QString &actionId, const InputChoice &input, const QVariantMap &forwarded,
                                  const QString &failure)
{
    const std::optional<plugin::Action> action = m_plugins->action(actionId);
    if (!action)
        return ApiResult::notAvailable(tr("Ação indisponível: %1 (plugin desativado ou inexistente).").arg(actionId));
    if (!action->remote)
        return ApiResult::failure(tr("A ação %1 não pode ser disparada pela API.").arg(actionId));
    if (!input.id)
        return ApiResult::failure(tr("Input não encontrado: %1").arg(input.asked));
    if (!m_plugins->runActionWith(actionId, *input.id, forwarded))
        return ApiResult::failure(failure);
    return ApiResult::success();
}

ApiPluginFunctions::InputChoice ApiPluginFunctions::inputOf(const ApiParams &params) const
{
    const auto value = params.constFind(InputKey);
    if (value == params.cend())
        return {NoInput, {}};
    const InputId id = ApiInputs::resolve(*m_inputs, *value);
    return {id == NoInput ? std::nullopt : std::optional<InputId>(id), *value};
}

// Sem `input`, o do state.hymnal (a apresentação que o app mostra), para a função mexer no
// que o app está vendo; sem state, o plugin escolhe (o input Hinário no ar).
ApiPluginFunctions::InputChoice ApiPluginFunctions::hymnalInputOf(const ApiParams &params) const
{
    if (params.contains(InputKey))
        return inputOf(params);
    const int published = m_plugins->apiStates().value(HymnalStateKey).toObject().value(StateInputKey).toInt();
    return {published > 0 ? published : NoInput, {}};
}

} // namespace take
