#pragma once

#include "Webhook.h"

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVariantList>

#include <optional>

namespace fourclip {

// Evento que vem de fora do 4clip (um plugin ativo o declarou). Textos já traduzidos.
struct ExternalWebhookEvent
{
    QString name;  // "hymn.changed"
    QString group; // chave do grupo ("church"); desconhecida vai para "church"
    QString label;
    QString when;
    QString source; // nome de quem publica ("Meu Hinário")
    QJsonObject example;

    bool operator==(const ExternalWebhookEvent &) const = default;
};

// Catálogo da tela Novo webhook: os eventos do 4clip (WebhookEvents) mais os publicados pelos
// plugins ativos. Evento esperado de plugin (hymn.changed, bible.changed) que nenhum plugin
// ativo declara aparece desligado, com o motivo; o mesmo para um evento assinado por algum
// webhook cujo plugin foi desativado (o webhook continua salvo, sem quebrar).
class WebhookCatalog
{
public:
    // Troca os eventos de plugins. Nome do 4clip, "test" ou repetido é ignorado. false: igual.
    bool setExternal(const QList<ExternalWebhookEvent> &events);
    bool isExternal(const QString &name) const;
    // Pode ser assinado agora: do 4clip ou de um plugin ativo.
    bool isAvailable(const QString &name) const;
    QStringList availableNames() const;
    // `data` de exemplo: do plugin, se ele declarou; senão o do 4clip (WebhookEvents::example).
    QJsonObject example(const QString &name) const;
    // Um rascunho pode assinar só eventos disponíveis, exceto os que o webhook salvo já
    // assinava (de um plugin desativado agora).
    Webhook::Problem problem(const Webhook &draft, const std::optional<Webhook> &saved) const;
    // Grupos traduzidos na ordem da tela: [{key, name, events: [{name, label, when, available,
    // reason}]}]. `subscribed`: eventos assinados pelos webhooks (os órfãos aparecem em Igreja).
    QVariantList groups(const QStringList &subscribed) const;
    // Os assinados que nenhum plugin ativo declara agora (vão para Igreja, desligados).
    QVariantList orphans(const QStringList &subscribed) const;

private:
    QVariantList eventsOf(const QString &groupKey, const QStringList &subscribed) const;
    const ExternalWebhookEvent *external(const QString &name) const;

    QList<ExternalWebhookEvent> m_external;
};

} // namespace fourclip
