// Assistente de IA do AppController (docs/ASSISTENTE.md): a chave e o ligado (Configurações ›
// Assistente), o cliente da API da Claude e o controlador da conversa. Fora de AppController.cpp
// para a raiz de composição não crescer.
#include "AppController.h"

#include "ApiController.h"
#include "AssistantController.h"
#include "AssistantSettingsController.h"
#include "ClaudeAiClient.h"
#include "SecretStore.h"

#include <QNetworkAccessManager>
#include <QPointer>

namespace fourclip {

// Depois de createApi(): o assistente executa pelas mesmas funções da API (sem token, com as
// permissões dele) e lê o mesmo estado.
void AppController::createAssistant()
{
    m_assistantSettings = new AssistantSettingsController(m_settings, m_secrets.get(), this);
    const QPointer<AssistantSettingsController> settings(m_assistantSettings);
    auto *client = new ClaudeAiClient({new QNetworkAccessManager(this),
                                       [settings] { return settings ? settings->key() : QString(); }});
    m_assistant = new AssistantController({m_api->functions(), m_api->state(), m_inputs, client}, this);
    // Filho do assistente: some depois dele (o destrutor do assistente ainda cancela o pedido).
    client->setParent(m_assistant);
}

} // namespace fourclip
