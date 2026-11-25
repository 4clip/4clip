#pragma once

#include <QJsonObject>
#include <QString>

namespace fourclip::AssistantPrompt {

// As regras fixas do assistente (texto de sistema). Não muda com o idioma da interface: a IA
// responde no idioma em que o operador escreveu.
QString system();

// O estado da API (ApiState::state) sem o que não precisa ir para a nuvem: endereço e portas do
// computador e as URLs dos inputs Navegador (podem ter tokens de painéis da igreja).
QJsonObject context(QJsonObject state);

} // namespace fourclip::AssistantPrompt
