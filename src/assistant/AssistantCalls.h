#pragma once

#include "ActionCatalog.h"
#include "AiClient.h"
#include "ApiPermissions.h"

#include <QCoreApplication>
#include <QList>
#include <QStringList>

#include <optional>

namespace fourclip {

class ApiFunctions;
class AssistantMessagesModel;
class InputModel;

// As ferramentas que a IA pediu numa resposta: roda as que podem rodar direto e para no
// primeiro cartão que espera o operador (confirmação ou escolha). Quando todas acabam, os
// resultados voltam para a IA (takeResults).
//
// A regra de quando pedir confirmação está aqui (nível de risco da ação), não na IA nem no QML.
class AssistantCalls
{
    Q_DECLARE_TR_FUNCTIONS(AssistantCalls)

public:
    struct Deps
    {
        ApiFunctions *functions = nullptr;
        const InputModel *inputs = nullptr;
        AssistantMessagesModel *messages = nullptr;
    };

    // Leitura, Inputs e Transmissão. Áudio fica de fora na primeira versão.
    static ApiPermissions defaultPermissions();

    explicit AssistantCalls(Deps deps);

    void setPermissions(ApiPermissions permissions) { m_permissions = permissions; }
    ApiPermissions permissions() const { return m_permissions; }
    // As ferramentas para a IA: só as ações cujas funções existem neste app.
    QJsonArray tools() const;

    // Começa a tratar as ferramentas de uma resposta.
    void start(const QList<AiToolCall> &calls);
    bool waiting() const { return m_waiting.has_value(); }
    bool finished() const { return !waiting() && m_queue.isEmpty(); }
    QList<AiToolResult> takeResults();

    // Respostas do operador a um cartão. false se o cartão não é o que está esperando.
    bool confirm(int messageId);
    bool cancel(int messageId);
    bool choose(int messageId, const QString &value);
    // Desiste de tudo (conversa apagada, IA falhou): o cartão pendente fica cancelado.
    void abandon();

private:
    struct Waiting
    {
        int messageId = 0;
        AiToolCall call;
        std::optional<AssistantAction> action; // vazio numa escolha
        ApiParams params;
        QStringList values; // escolha: os valores aceitos
    };

    ActionCatalog catalog() const;
    void runQueue();
    void handle(const AiToolCall &call);
    void handleAction(const AiToolCall &call, const AssistantAction &action);
    void askChoice(const AiToolCall &call);
    // Motivo para nem mostrar o cartão: sem permissão, input que não existe.
    QString precheck(const AssistantAction &action, const ApiParams &params) const;
    void runNow(const AiToolCall &call, const AssistantAction &action, const ApiParams &params);
    void failAction(const AiToolCall &call, const AssistantAction &action, const QString &error);
    void finish(const QString &callId, const QString &content, bool error);
    std::optional<Waiting> takeWaiting(int messageId);

    Deps m_deps;
    ApiPermissions m_permissions = defaultPermissions();
    ActionCatalog m_catalog;
    QList<AiToolCall> m_queue;
    QList<AiToolResult> m_results;
    std::optional<Waiting> m_waiting;
};

} // namespace fourclip
