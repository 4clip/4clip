#include "WebhookTexts.h"

#include "WebhookDelivery.h"

#include <QCoreApplication>

namespace fourclip::WebhookTexts {

namespace {

QString translated(const char *text)
{
    return QCoreApplication::translate("WebhookTexts", text);
}

} // namespace

QString problem(Webhook::Problem problem)
{
    switch (problem) {
    case Webhook::Problem::None: return {};
    case Webhook::Problem::MissingName: return translated(QT_TRANSLATE_NOOP("WebhookTexts", "Dê um nome ao webhook."));
    case Webhook::Problem::InvalidUrl:
        return translated(QT_TRANSLATE_NOOP("WebhookTexts", "Use um endereço que comece com http:// ou https://."));
    case Webhook::Problem::CredentialsInUrl:
        return translated(QT_TRANSLATE_NOOP("WebhookTexts",
            "Tire usuário e senha da URL: use um cabeçalho extra Authorization, que fica no cofre do sistema."));
    case Webhook::Problem::NoEvents:
        return translated(QT_TRANSLATE_NOOP("WebhookTexts", "Escolha ao menos um evento."));
    case Webhook::Problem::UnknownEvent:
        return translated(QT_TRANSLATE_NOOP("WebhookTexts", "Há um evento que o 4clip não conhece."));
    case Webhook::Problem::InvalidHeader:
        return translated(QT_TRANSLATE_NOOP(
            "WebhookTexts", "Cabeçalho inválido: use só letras, números e - no nome, sem quebra de linha no valor."));
    case Webhook::Problem::ReservedHeader:
        return translated(QT_TRANSLATE_NOOP(
            "WebhookTexts", "Content-Type, User-Agent e os cabeçalhos X-4clip-* são definidos pelo 4clip."));
    case Webhook::Problem::TooManyHeaders:
        return translated(QT_TRANSLATE_NOOP("WebhookTexts", "Use no máximo 10 cabeçalhos extras."));
    case Webhook::Problem::UnavailableEvent:
        return translated(QT_TRANSLATE_NOOP("WebhookTexts", "Há um evento que nenhum plugin ativo publica."));
    }
    return {};
}

QString result(const WebhookDelivery &delivery, int timeoutSeconds)
{
    if (delivery.succeeded())
        return translated(QT_TRANSLATE_NOOP("WebhookTexts", "Recebido: %1 em %2 ms"))
            .arg(delivery.statusCode)
            .arg(delivery.durationMs);
    if (delivery.timedOut)
        return translated(QT_TRANSLATE_NOOP("WebhookTexts", "Sem resposta em %1 s")).arg(timeoutSeconds);
    if (delivery.statusCode != 0 && !delivery.error.isEmpty())
        return translated(QT_TRANSLATE_NOOP("WebhookTexts", "O servidor respondeu %1 em %2 ms. %3"))
            .arg(delivery.statusCode)
            .arg(delivery.durationMs)
            .arg(delivery.error);
    if (delivery.statusCode != 0)
        return translated(QT_TRANSLATE_NOOP("WebhookTexts", "O servidor respondeu %1 em %2 ms"))
            .arg(delivery.statusCode)
            .arg(delivery.durationMs);
    return translated(QT_TRANSLATE_NOOP("WebhookTexts", "Não foi possível conectar: %1")).arg(delivery.error);
}

} // namespace fourclip::WebhookTexts
