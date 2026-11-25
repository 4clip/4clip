#pragma once

#include <QString>

namespace fourclip {

class SecretStore;

// A chave de API da Anthropic que o usuário colou (Configurações › Assistente). Fica no cofre do
// sistema, nunca no preset nem nas configurações em texto, e vale para o computador.
class AssistantKey
{
public:
    static inline const QString SecretName = QStringLiteral("assistant/anthropic-api-key");
    // Quantos caracteres do fim aparecem na tela ("sk-ant-…a1b2").
    static constexpr int VisibleTail = 4;

    explicit AssistantKey(SecretStore *secrets);

    // Vazio se não há chave (ou o cofre não deixou ler).
    QString value() const;
    bool present() const { return !value().isEmpty(); }
    // Guarda a chave sem espaços nas pontas. Chave vazia apaga. false se o cofre recusou.
    bool save(const QString &key);
    void clear();
    // A chave mascarada para a tela; vazio se não há chave.
    QString masked() const;

private:
    SecretStore *m_secrets = nullptr;
};

} // namespace fourclip
