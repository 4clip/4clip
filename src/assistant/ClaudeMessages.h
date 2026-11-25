#pragma once

#include "AiClient.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QJsonObject>
#include <QString>

namespace fourclip {

// Modelo e ajustes do pedido à API da Claude.
struct ClaudeSettings
{
    // O mais capaz da linha Opus. Trocar por um mais rápido (Haiku) é decisão de produto, depois
    // de medir no conjunto de frases (docs/ASSISTENTE.md › Modelo, custo e latência).
    QString model = QStringLiteral("claude-opus-5-5");
    // "medium" é o padrão do modelo; menos esforço responde mais rápido, mais esforço pensa mais.
    QString effort = QStringLiteral("medium");
    int maxTokens = 16000;
};

// Conversão entre a conversa do assistente (AiRequest/AiReply) e a API Messages da Claude.
// Sem rede: o ClaudeAiClient manda o corpo e entrega a resposta para reply().
//
// O pedido segue as regras da API para conversas com ferramentas:
//   - histórico só cresce: a resposta da IA volta como chegou (thinking com assinatura incluído)
//     e o estado do 4clip vai num bloco de texto do turno em que foi lido;
//   - `thinking.block_binding` com "drop_block": se o histórico mudar (ferramentas diferentes
//     porque um plugin foi ligado), a API descarta o raciocínio antigo em vez de recusar;
//   - `fallbacks: "default"`: se o modelo recusar por engano, a API tenta outro modelo;
//   - cache automático do prefixo (regras e ferramentas não mudam entre pedidos).
class ClaudeMessages
{
    Q_DECLARE_TR_FUNCTIONS(ClaudeMessages)

public:
    static inline const QByteArray ApiVersion = QByteArrayLiteral("2026-10-21");
    static inline const QByteArray Betas =
        QByteArrayLiteral("server-side-fallback-2026-07-01,thinking-binding-controls-2026-08-01");

    static QJsonObject body(const AiRequest &request, const ClaudeSettings &settings);
    // A resposta HTTP (status e corpo) convertida. `status` 0: não houve resposta HTTP.
    static AiReply reply(int status, const QByteArray &body);
    // Falha de rede antes de qualquer resposta HTTP, em texto para o operador.
    static AiReply networkFailure(bool timedOut);
    // Sem chave de API: falha sem ir à rede.
    static AiReply missingKey();

private:
    static QJsonArray messages(const QList<AiTurn> &turns);
    static QJsonObject message(const AiTurn &turn);
    static AiReply success(const QJsonObject &json);
    static QString httpError(int status, const QJsonObject &json);
};

} // namespace fourclip
