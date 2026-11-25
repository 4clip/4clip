#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QString>

#include <functional>

namespace airo {

// A conversa com a IA, num formato que não depende do fornecedor. A implementação real
// (API da Claude por HTTP) converte para o formato dela; os testes usam um cliente falso.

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

    static AiTurn user(const QString &text) { return {Role::User, text, {}, {}}; }
    static AiTurn assistant(const QString &text, const QList<AiToolCall> &calls) { return {Role::Assistant, text, calls, {}}; }
    static AiTurn toolResults(const QList<AiToolResult> &results) { return {Role::ToolResults, {}, {}, results}; }
};

struct AiRequest
{
    QString system;     // regras fixas do assistente
    QList<AiTurn> turns;
    QJsonArray tools;    // ferramentas, no formato de esquema (ActionCatalog::tools)
    QJsonObject context; // estado do Airo agora (o "state" da API)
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

    static AiReply failure(const QString &error) { return {Status::Failed, {}, {}, error}; }
    static AiReply refusal() { return {Status::Refused, {}, {}, {}}; }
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

} // namespace airo
