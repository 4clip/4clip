#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QString>

#include <functional>

namespace fourclip {

// A conversa com a IA, num formato que não depende do fornecedor. A implementação real
// (ClaudeAiClient, API da Claude por HTTP) converte para o formato dela; os testes usam um
// cliente falso.
//
// A conversa só cresce: um turno nunca muda depois de entrar (a API da Claude confere que o
// histórico enviado é o mesmo que gerou o raciocínio guardado). O estado do 4clip vai preso ao
// turno em que foi lido, e a resposta da IA volta exatamente como chegou (`raw`).

// A IA pediu para rodar uma ferramenta.
struct AiToolCall
{
    QString id; // devolvido no resultado
    QString name;
    QJsonObject input;
};

// O que aconteceu com uma ferramenta pedida.
struct AiToolResult
{
    QString callId;
    QString content;
    bool error = false;
};

// Um turno da conversa.
struct AiTurn
{
    enum class Role {
        User,        // o operador escreveu `text`
        Assistant,   // a IA respondeu `text` e/ou pediu `calls`
        ToolResults, // os resultados das ferramentas pedidas no turno anterior
    };

    Role role = Role::User;
    QString text;
    QList<AiToolCall> calls;
    QList<AiToolResult> results;
    QJsonObject context; // User e ToolResults: o estado do 4clip quando o turno entrou
    QJsonArray raw;      // Assistant: a resposta como o fornecedor mandou (reenviada sem mudança)

    static AiTurn user(const QString &text, const QJsonObject &context)
    {
        return {Role::User, text, {}, {}, context, {}};
    }
    static AiTurn assistant(const QString &text, const QList<AiToolCall> &calls, const QJsonArray &raw)
    {
        return {Role::Assistant, text, calls, {}, {}, raw};
    }
    static AiTurn toolResults(const QList<AiToolResult> &results, const QJsonObject &context)
    {
        return {Role::ToolResults, {}, {}, results, context, {}};
    }
};

struct AiRequest
{
    QString system;  // regras fixas do assistente
    QList<AiTurn> turns;
    QJsonArray tools; // ferramentas, no formato de esquema (ActionCatalog::tools)
};

struct AiReply
{
    enum class Status {
        Ok,
        Failed,  // rede, tempo esgotado, chave inválida, limite: `error` explica
        Refused, // a IA recusou o pedido
    };

    Status status = Status::Ok;
    QString text;
    QList<AiToolCall> calls;
    QString error;
    QJsonArray raw; // a resposta como o fornecedor mandou (vai para AiTurn::raw)

    static AiReply failure(const QString &error) { return {Status::Failed, {}, {}, error, {}}; }
    static AiReply refusal() { return {Status::Refused, {}, {}, {}, {}}; }
    static AiReply answer(const QString &text, const QList<AiToolCall> &calls, const QJsonArray &raw = {})
    {
        return {Status::Ok, text, calls, {}, raw};
    }
};

// A porta para a IA. Um pedido por vez: quem chama espera a resposta antes de mandar outro.
class AiClient
{
public:
    using Done = std::function<void(const AiReply &)>;

    virtual ~AiClient() = default;

    // `done` é chamado uma vez, mais tarde (nunca dentro de send), com a resposta ou a falha.
    virtual void send(const AiRequest &request, Done done) = 0;
    // Desiste do pedido em andamento: `done` não é mais chamado.
    virtual void cancel() = 0;
};

} // namespace fourclip
