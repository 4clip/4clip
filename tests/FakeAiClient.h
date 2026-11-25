#pragma once

#include "AiClient.h"

#include <utility>

namespace airo::test {

// Cliente de IA falso: guarda cada pedido e só responde quando o teste manda (reply), para dar
// para conferir o estado no meio da conversa ("pensando", cartão esperando).
class FakeAiClient : public AiClient
{
public:
    QList<AiRequest> requests;
    int cancels = 0;

    void send(const AiRequest &request, Done done) override
    {
        requests.append(request);
        m_pending = done;
        m_last = std::move(done);
    }

    void cancel() override
    {
        ++cancels;
        m_pending = nullptr;
    }

    bool pending() const { return bool(m_pending); }

    // Responde o pedido em andamento.
    void reply(const AiReply &reply)
    {
        Done done = std::exchange(m_pending, nullptr);
        if (done)
            done(reply);
    }

    // Responde o último pedido mesmo depois de cancelado (uma resposta que chegou atrasada).
    void replyLate(const AiReply &reply) const
    {
        if (m_last)
            m_last(reply);
    }

    static AiReply text(const QString &text) { return {AiReply::Status::Ok, text, {}, {}}; }

    static AiReply calls(const QList<AiToolCall> &calls, const QString &text = {})
    {
        return {AiReply::Status::Ok, text, calls, {}};
    }

    static AiToolCall call(const QString &name, const QJsonObject &input = {}, const QString &id = QStringLiteral("c1"))
    {
        return {id, name, input};
    }

private:
    Done m_pending;
    Done m_last;
};

} // namespace airo::test
