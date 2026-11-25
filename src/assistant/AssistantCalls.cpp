#include "AssistantCalls.h"

#include "ActionSummary.h"
#include "ApiFunctions.h"
#include "ApiInputs.h"
#include "AssistantMessagesModel.h"
#include "InputModel.h"

#include <QJsonDocument>
#include <QVariantMap>

#include <utility>

namespace fourclip {

namespace {

using Kind = AssistantMessage::Kind;
using State = AssistantMessage::State;

const QString InputKey = QStringLiteral("input");

// As opções válidas de um ask_choice (com label e value, sem value repetido), para o cartão.
QVariantList choiceOptions(const QJsonArray &options, QStringList *values)
{
    QVariantList shown;
    for (const QJsonValue &each : options) {
        const QJsonObject option = each.toObject();
        const QString label = option.value(QStringLiteral("label")).toString().trimmed();
        const QString value = option.value(QStringLiteral("value")).toString().trimmed();
        if (label.isEmpty() || value.isEmpty() || values->contains(value))
            continue;
        values->append(value);
        shown.append(QVariantMap{{QStringLiteral("label"), label},
                                 {QStringLiteral("value"), value},
                                 {QStringLiteral("detail"), option.value(QStringLiteral("detail")).toString()}});
    }
    return shown;
}

QString contentOf(const ApiResult &result)
{
    return QString::fromUtf8(QJsonDocument(result.toJson()).toJson(QJsonDocument::Compact));
}

} // namespace

ApiPermissions AssistantCalls::defaultPermissions()
{
    return ApiPermission::Read | ApiPermission::Inputs | ApiPermission::Broadcast;
}

AssistantCalls::AssistantCalls(Deps deps)
    : m_deps(deps)
    , m_catalog(QList<AssistantAction>{})
{
    Q_ASSERT(deps.functions && deps.inputs && deps.messages);
}

QJsonArray AssistantCalls::tools() const
{
    return catalog().tools();
}

void AssistantCalls::start(const QList<AiToolCall> &calls)
{
    // Refeito a cada resposta: os nomes dos cartões seguem o idioma atual da interface.
    m_catalog = catalog();
    m_queue.append(calls);
    runQueue();
}

QList<AiToolResult> AssistantCalls::takeResults()
{
    return std::exchange(m_results, {});
}

bool AssistantCalls::confirm(int messageId)
{
    std::optional<Waiting> waiting = takeWaiting(messageId);
    if (!waiting || !waiting->action)
        return false;
    const ApiResult result = m_deps.functions->execute(waiting->action->function, waiting->params, m_permissions);
    m_deps.messages->resolve(messageId, result.ok ? State::Done : State::Failed, result.error);
    finish(waiting->call.id, contentOf(result), !result.ok);
    runQueue();
    return true;
}

bool AssistantCalls::cancel(int messageId)
{
    std::optional<Waiting> waiting = takeWaiting(messageId);
    if (!waiting)
        return false;
    m_deps.messages->resolve(messageId, State::Cancelled);
    finish(waiting->call.id, QStringLiteral("O operador cancelou. Não tente de novo sem um novo pedido."), false);
    runQueue();
    return true;
}

bool AssistantCalls::choose(int messageId, const QString &value)
{
    if (!m_waiting || m_waiting->messageId != messageId || !m_waiting->values.contains(value))
        return false;
    const Waiting waiting = *takeWaiting(messageId);
    m_deps.messages->resolve(messageId, State::Done, {}, value);
    finish(waiting.call.id, QStringLiteral("O operador escolheu: %1").arg(value), false);
    runQueue();
    return true;
}

void AssistantCalls::abandon()
{
    if (m_waiting)
        m_deps.messages->resolve(m_waiting->messageId, State::Cancelled);
    m_waiting.reset();
    m_queue.clear();
    m_results.clear();
}

ActionCatalog AssistantCalls::catalog() const
{
    return ActionCatalog().available(m_deps.functions->names());
}

void AssistantCalls::runQueue()
{
    while (!waiting() && !m_queue.isEmpty())
        handle(m_queue.takeFirst());
}

void AssistantCalls::handle(const AiToolCall &call)
{
    if (call.name == ActionCatalog::AskChoiceTool) {
        askChoice(call);
        return;
    }
    const AssistantAction *action = m_catalog.find(call.name);
    if (!action) {
        finish(call.id, QStringLiteral("Ferramenta desconhecida: %1").arg(call.name), true);
        return;
    }
    handleAction(call, *action);
}

void AssistantCalls::handleAction(const AiToolCall &call, const AssistantAction &action)
{
    QString error;
    const std::optional<ApiParams> params = ActionCatalog::params(action, call.input, &error);
    if (params && error.isEmpty())
        error = precheck(action, *params);
    if (!error.isEmpty()) {
        failAction(call, action, error);
        return;
    }
    if (!needsConfirmation(action.risk)) {
        runNow(call, action, *params);
        return;
    }
    AssistantMessage card = AssistantMessage::of(Kind::Confirm, ActionSummary::of(action, *params, *m_deps.inputs), {}, State::Pending);
    card.danger = action.risk == ActionRisk::Stop;
    m_waiting = Waiting{m_deps.messages->append(card), call, action, *params, {}};
}

void AssistantCalls::askChoice(const AiToolCall &call)
{
    const QString question = call.input.value(QStringLiteral("question")).toString().trimmed();
    QStringList values;
    const QVariantList options = choiceOptions(call.input.value(QStringLiteral("options")).toArray(), &values);
    if (question.isEmpty() || values.size() < ActionCatalog::MinChoiceOptions
        || values.size() > ActionCatalog::MaxChoiceOptions) {
        finish(call.id, QStringLiteral("ask_choice precisa de uma pergunta e de 2 a 8 opções diferentes com label e value."),
               true);
        return;
    }
    AssistantMessage card = AssistantMessage::of(Kind::Choice, question, {}, State::Pending);
    card.options = options;
    m_waiting = Waiting{m_deps.messages->append(card), call, std::nullopt, {}, values};
}

QString AssistantCalls::precheck(const AssistantAction &action, const ApiParams &params) const
{
    const std::optional<ApiPermission> permission = m_deps.functions->permissionOf(action.function);
    if (!permission || !m_permissions.testFlag(*permission))
        return tr("O assistente não tem permissão para: %1.").arg(action.label);
    const auto input = params.constFind(InputKey);
    if (input != params.cend() && ApiInputs::resolve(*m_deps.inputs, *input) == NoInput)
        return tr("Input não encontrado: %1").arg(*input);
    return {};
}

void AssistantCalls::runNow(const AiToolCall &call, const AssistantAction &action, const ApiParams &params)
{
    const ApiResult result = m_deps.functions->execute(action.function, params, m_permissions);
    // Uma consulta (procurar hino) não vira linha no chat: a IA responde com o que achou.
    if (action.risk != ActionRisk::Read) {
        m_deps.messages->append(AssistantMessage::of(Kind::Action, ActionSummary::of(action, params, *m_deps.inputs),
                                                     result.error, result.ok ? State::Done : State::Failed));
    }
    finish(call.id, contentOf(result), !result.ok);
}

void AssistantCalls::failAction(const AiToolCall &call, const AssistantAction &action, const QString &error)
{
    m_deps.messages->append(AssistantMessage::of(Kind::Action, action.label, error, State::Failed));
    finish(call.id, error, true);
}

void AssistantCalls::finish(const QString &callId, const QString &content, bool error)
{
    m_results.append(AiToolResult{callId, content, error});
}

std::optional<AssistantCalls::Waiting> AssistantCalls::takeWaiting(int messageId)
{
    if (!m_waiting || m_waiting->messageId != messageId)
        return std::nullopt;
    return std::exchange(m_waiting, std::nullopt);
}

} // namespace fourclip
