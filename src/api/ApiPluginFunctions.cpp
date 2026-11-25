#include "ApiPluginFunctions.h"

#include "ApiInputs.h"
#include "ApiQueuePositions.h"
#include "InputModel.h"
#include "PluginRegistry.h"

#include <QJsonArray>

namespace fourclip {

namespace {

const QString ActionKey = QStringLiteral("action");
const QString InputKey = QStringLiteral("input");
const QString ValueKey = QStringLiteral("value");
const QString NumberKey = QStringLiteral("number");
const QString HymnalKey = QStringLiteral("hymnal");
const QString HymnalStateKey = QStringLiteral("hymnal"); // state.hymnal, do Meu Hinário
const QString StateInputKey = QStringLiteral("input");
const QString QueueKey = QStringLiteral("queue");
const QString IndexKey = QStringLiteral("index");
const QString FromKey = QStringLiteral("from");
const QString ToKey = QStringLiteral("to");
const QString QueryKey = QStringLiteral("query");
const QString LimitKey = QStringLiteral("limit");
const QString SearchQuery = QStringLiteral("meuhinario.search"); // FourclipPlugin::query do Meu Hinário

QVariantMap forwardedOf(const QStringList &keys, const ApiParams &params)
{
    QVariantMap forwarded;
    for (const QString &key : keys) {
        if (!params.value(key).trimmed().isEmpty())
            forwarded.insert(key, params.value(key).trimmed());
    }
    return forwarded;
}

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

void ApiPluginFunctions::addQueriesTo(const Register &add)
{
    add(QStringLiteral("HymnSearch"), [this](const ApiParams &params) { return hymnSearch(params); });
}

// Ações do plugin Meu Hinário (plugins/meuhinario/app/Actions.h). Tabela: função nova do
// hinário é uma linha a mais.
const QList<ApiPluginFunctions::HymnFunction> &ApiPluginFunctions::hymnFunctions()
{
    const QStringList hymnParams{NumberKey, HymnalKey};
    static const QList<HymnFunction> table{
        {"HymnNext", "meuhinario.next", {}, 0,
         QT_TRANSLATE_NOOP("ApiPluginFunctions", "Nada a fazer: sem hino no Hinário ou já na última tela.")},
        {"HymnPrevious", "meuhinario.previous", {}, 0,
         QT_TRANSLATE_NOOP("ApiPluginFunctions", "Nada a fazer: sem hino no Hinário ou já na primeira tela.")},
        {"HymnFirst", "meuhinario.first", {}, 0, QT_TRANSLATE_NOOP("ApiPluginFunctions", "Sem input Hinário no preset.")},
        {"HymnStanza", "meuhinario.stanza", {ValueKey}, 1,
         QT_TRANSLATE_NOOP("ApiPluginFunctions", "Estrofe não encontrada no hino atual: %1")},
        {"HymnShow", "meuhinario.present", {}, 0, QT_TRANSLATE_NOOP("ApiPluginFunctions", "Sem input Hinário no preset.")},
        {"HymnHide", "meuhinario.stop", {}, 0, QT_TRANSLATE_NOOP("ApiPluginFunctions", "Sem input Hinário no preset.")},
        {"HymnToggle", "meuhinario.toggle", {}, 0, QT_TRANSLATE_NOOP("ApiPluginFunctions", "Sem input Hinário no preset.")},
        {"HymnOpen", "meuhinario.open", hymnParams, 1,
         QT_TRANSLATE_NOOP("ApiPluginFunctions",
                           "Hino %1 não encontrado no Meu Hinário deste computador, ou não há input Hinário no preset.")},
        {"HymnQueueAdd", "meuhinario.queueAdd", hymnParams, 1,
         QT_TRANSLATE_NOOP("ApiPluginFunctions",
                           "Hino %1 não encontrado no Meu Hinário deste computador, ou não há input Hinário no preset.")},
        {"HymnQueueNext", "meuhinario.nextHymn", {}, 0,
         QT_TRANSLATE_NOOP("ApiPluginFunctions", "Não há próximo hino na fila.")},
        {"HymnQueuePrevious", "meuhinario.previousHymn", {}, 0,
         QT_TRANSLATE_NOOP("ApiPluginFunctions", "Não há hino anterior na fila.")},
        {"HymnQueueRemove", "meuhinario.queueRemove", {IndexKey}, 1,
         QT_TRANSLATE_NOOP("ApiPluginFunctions",
                           "Não foi possível tirar da fila a posição %1: ela não existe ou é o hino aberto."),
         Check::QueuePositions},
        {"HymnQueueMove", "meuhinario.queueMove", {FromKey, ToKey}, 2,
         QT_TRANSLATE_NOOP("ApiPluginFunctions",
                           "Não foi possível mover o hino da posição %1 para a %2: uma das duas não existe na fila."),
         Check::QueuePositions},
    };
    return table;
}

// Só os parâmetros que a ação declara vão ao plugin; os outros são ignorados.
ApiResult ApiPluginFunctions::pluginAction(const ApiParams &params)
{
    const QString action = params.value(ActionKey).trimmed();
    if (action.isEmpty())
        return ApiResult::failure(tr("Esta função precisa do parâmetro action (ex.: meuhinario.next)."));
    const QVariantMap forwarded = forwardedOf(m_plugins->action(action).value_or(plugin::Action{}).parameters, params);
    return run(action, inputOf(params), forwarded, tr("O plugin não executou %1: nada a fazer agora.").arg(action));
}

ApiResult ApiPluginFunctions::hymn(const HymnFunction &function, const ApiParams &params)
{
    const QString action = QString::fromLatin1(function.action);
    if (!m_plugins->hasAction(action))
        return ApiResult::notAvailable(tr("O plugin Meu Hinário está desativado (Configurações › Plugins)."));
    if (const std::optional<ApiResult> missing = missingParameter(function, params))
        return *missing;
    const InputChoice input = hymnalInputOf(params);
    if (function.check == Check::QueuePositions) {
        if (const QString error = queuePositionsError(function, params, input); !error.isEmpty())
            return ApiResult::failure(error);
    }
    return run(action, input, forwardedOf(function.parameters, params), failureOf(function, params));
}

// %1 e %2 = os dois primeiros parâmetros da função, na ordem da tabela (um arg() só, para um
// valor com "%1" não ser trocado de novo).
QString ApiPluginFunctions::failureOf(const HymnFunction &function, const ApiParams &params)
{
    const QString failure = tr(function.failure);
    const QString first = params.value(function.parameters.value(0)).trimmed();
    if (failure.contains(QLatin1String("%2")))
        return failure.arg(first, params.value(function.parameters.value(1)).trimmed());
    return failure.contains(QLatin1String("%1")) ? failure.arg(first) : failure;
}

std::optional<ApiResult> ApiPluginFunctions::missingParameter(const HymnFunction &function, const ApiParams &params)
{
    for (int i = 0; i < function.requiredCount && i < function.parameters.size(); ++i) {
        const QString &key = function.parameters.at(i);
        if (params.value(key).trimmed().isEmpty())
            return ApiResult::failure(tr("Esta função precisa do parâmetro %1.").arg(key));
    }
    return std::nullopt;
}

// A fila do state.hymnal.queue vale quando a função age na apresentação que o state mostra:
// sem `input` ou com o input do state. Com outra apresentação, só o formato (o plugin decide).
QString ApiPluginFunctions::queuePositionsError(const HymnFunction &function, const ApiParams &params,
                                                const InputChoice &input) const
{
    const QJsonObject state = m_plugins->apiStates().value(HymnalStateKey).toObject();
    const bool askedForStateInput = input.asked.isEmpty() || (input.id && *input.id == publishedHymnalInput());
    std::optional<QJsonArray> queue;
    if (askedForStateInput && state.contains(QueueKey))
        queue = state.value(QueueKey).toArray();
    return ApiQueuePositions(queue).errorIn(params, function.parameters);
}

// Só leitura: procura no cache do Meu Hinário deste computador (FourclipPlugin::query).
ApiResult ApiPluginFunctions::hymnSearch(const ApiParams &params)
{
    if (params.value(QueryKey).trimmed().isEmpty())
        return ApiResult::failure(tr("Esta função precisa do parâmetro %1.").arg(QueryKey));
    QVariantMap forwarded = forwardedOf({QueryKey, HymnalKey}, params);
    if (params.contains(LimitKey)) {
        bool ok = false;
        const int limit = params.value(LimitKey).trimmed().toInt(&ok);
        if (!ok || limit < 1)
            return ApiResult::failure(tr("O parâmetro limit tem que ser um número inteiro a partir de 1."));
        forwarded.insert(LimitKey, QString::number(limit)); // o plugin corta no máximo dele
    }
    const std::optional<QVariantMap> answer = m_plugins->query(SearchQuery, forwarded);
    if (!answer)
        return ApiResult::notAvailable(tr("O plugin Meu Hinário está desativado (Configurações › Plugins)."));
    return ApiResult::success(QJsonObject::fromVariantMap(*answer));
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
// `input=` vazio vale como ausente.
ApiPluginFunctions::InputChoice ApiPluginFunctions::hymnalInputOf(const ApiParams &params) const
{
    if (!params.value(InputKey).trimmed().isEmpty())
        return inputOf(params);
    return {publishedHymnalInput(), {}};
}

InputId ApiPluginFunctions::publishedHymnalInput() const
{
    const int published = m_plugins->apiStates().value(HymnalStateKey).toObject().value(StateInputKey).toInt();
    return published > 0 ? published : NoInput;
}

} // namespace fourclip
