#pragma once

#include <QDateTime>
#include <QString>

namespace fourclip {

// Horários das entregas como a tela de Webhooks mostra (texto traduzido, no idioma atual).
namespace WebhookTimes {

// Lista de webhooks: "Hoje 10:42", "Ontem 20:14", "dom 21:34" (na semana) ou "08/11 21:34".
QString shortWhen(const QDateTime &when, const QDateTime &now);
// Entregas recentes: "10:42:18" hoje; nos outros dias como shortWhen.
QString deliveryWhen(const QDateTime &when, const QDateTime &now);

} // namespace WebhookTimes
} // namespace fourclip
