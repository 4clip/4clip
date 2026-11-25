#pragma once

#include <QString>

// Formato dos nomes de evento que saem para webhooks e para a API com ponto ("hymn.changed",
// "stream.started"). Uma regra só para o catálogo dos webhooks (WebhookEvents) e para os eventos
// que os plugins declaram (PluginEventRules).
namespace fourclip::EventName {

inline constexpr int MaxLength = 64;

// Minúsculas, números e "_", em duas partes ou mais separadas por ponto, até MaxLength. O ponto
// separa dos eventos do switcher na API ("program", "inputs"…).
bool isValid(const QString &name);

} // namespace fourclip::EventName
