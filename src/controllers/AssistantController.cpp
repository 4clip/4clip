#include "AssistantController.h"

#include "ApiState.h"
#include "AssistantMessagesModel.h"
#include "AssistantPrompt.h"
#include "Logging.h"

#include <QPointer>

namespace fourclip {

namespace {

using Kind = AssistantMessage::Kind;

} // namespace

AssistantController::AssistantController(Deps deps, QObject *parent)
    : QObject(parent)
    , m_deps(deps)
    , m_messages(new AssistantMessagesModel(this))
    , m_calls({deps.functions, deps.inputs, m_messages})
{
    Q_ASSERT(deps.functions && deps.state && deps.inputs && deps.client);
}

AssistantController::~AssistantController()
{
    m_deps.client->cancel();
}

bool AssistantController::send(const QString &text)
{
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty() || m_busy || waitingOperator())
        return false;
    m_messages->append(AssistantMessage::of(Kind::User, trimmed));
    m_turns.append(AiTurn::user(trimmed, context()));
    m_rounds = 0;
    request();
    return true;
}

void AssistantController::confirm(int messageId)
{
    if (m_calls.confirm(messageId))
        continueAfterCalls();
}

void AssistantController::cancel(int messageId)
{
    if (m_calls.cancel(messageId))
        continueAfterCalls();
}

void AssistantController::choose(int messageId, const QString &value)
{
    if (m_calls.choose(messageId, value))
        continueAfterCalls();
}

void AssistantController::clear()
{
    m_deps.client->cancel();
    ++m_generation;
    m_calls.abandon();
    m_turns.clear();
    m_stableTurns = 0;
    m_messages->clear();
    setBusy(false);
    updateWaiting();
}

void AssistantController::request()
{
    if (++m_rounds > MaxRoundsPerRequest) {
        stopWith(tr("O assistente parou: o pedido precisou de etapas demais. Tente pedir por partes."));
        return;
    }
    setBusy(true);
    const quint64 generation = m_generation;
    const QPointer<AssistantController> self(this);
    m_deps.client->send(buildRequest(), [self, generation](const AiReply &reply) {
        if (self && self->m_generation == generation)
            self->onReply(reply);
    });
}

void AssistantController::onReply(const AiReply &reply)
{
    setBusy(false);
    switch (reply.status) {
    case AiReply::Status::Failed:
        qCInfo(lcAssistant) << "A IA não respondeu:" << reply.error;
        stopWith(tr("O assistente não respondeu: %1").arg(reply.error));
        return;
    case AiReply::Status::Refused:
        stopWith(tr("O assistente não pode ajudar com esse pedido."));
        return;
    case AiReply::Status::Ok:
        acceptReply(reply);
        return;
    }
}

void AssistantController::acceptReply(const AiReply &reply)
{
    const AiTurn turn = AiTurn::assistant(reply.text.trimmed(), reply.calls, reply.raw);
    m_turns.append(turn);
    if (!turn.text.isEmpty())
        m_messages->append(AssistantMessage::of(Kind::Assistant, turn.text));
    if (reply.calls.isEmpty()) {
        m_stableTurns = m_turns.size();
        return;
    }
    qCDebug(lcAssistant) << "Ferramentas pedidas:" << reply.calls.size();
    m_calls.start(reply.calls);
    continueAfterCalls();
}

void AssistantController::continueAfterCalls()
{
    updateWaiting();
    if (!m_calls.finished())
        return;
    m_turns.append(AiTurn::toolResults(m_calls.takeResults(), context()));
    request();
}

void AssistantController::stopWith(const QString &notice)
{
    m_calls.abandon();
    m_turns.resize(m_stableTurns);
    m_messages->append(AssistantMessage::of(Kind::Notice, notice));
    setBusy(false);
    updateWaiting();
}

AiRequest AssistantController::buildRequest() const
{
    return {AssistantPrompt::system(), m_turns, m_calls.tools()};
}

QJsonObject AssistantController::context() const
{
    return AssistantPrompt::context(m_deps.state->state());
}

void AssistantController::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void AssistantController::updateWaiting()
{
    if (m_waiting == m_calls.waiting())
        return;
    m_waiting = m_calls.waiting();
    emit waitingOperatorChanged();
}

} // namespace fourclip
