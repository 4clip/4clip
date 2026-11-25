#pragma once

#include "WebhookDelivery.h"

#include <QHash>
#include <QList>
#include <QString>

namespace fourclip {

// Histórico das entregas: as últimas 50 de cada webhook, por 7 dias, num arquivo JSON
// ({"version":1,"deliveries":[…]}). Sem arquivo (caminho vazio) fica só na memória.
class DeliveryHistory
{
public:
    static constexpr int MaxPerWebhook = 50;
    static constexpr int RetentionDays = 7;

    explicit DeliveryHistory(QString filePath = {});

    // Lê o arquivo e já descarta o que passou de 7 dias. Arquivo ausente ou ilegível = vazio.
    void load(const QDateTime &now);
    // Grava tudo (QSaveFile: um arquivo pela metade nunca substitui o anterior).
    bool save() const;

    // Acrescenta ou troca pela `key`. Ordem pela hora do evento, a mais nova no começo; acima de
    // 50, a mais antiga sai. Uma entrega antiga que já tinha saído (nova tentativa depois de 50
    // novas) não volta.
    void put(const WebhookDelivery &delivery);
    // Linha onde `createdAt` entra numa lista da mais nova para a mais antiga (empate: antes
    // das que já estão); -1 se cairia depois da linha `limit`.
    static qsizetype rowFor(const QList<WebhookDelivery> &newestFirst, const QDateTime &createdAt, int limit);
    // Do mais novo para o mais antigo.
    QList<WebhookDelivery> of(const QString &webhookId) const { return m_byWebhook.value(webhookId); }
    // nullptr se não existe (ou já saiu do histórico).
    const WebhookDelivery *find(const QString &key) const;
    void removeWebhook(const QString &webhookId);
    // Tira o que é mais velho que 7 dias. true se tirou algo.
    bool prune(const QDateTime &now);

private:
    QString m_filePath;
    QHash<QString, QList<WebhookDelivery>> m_byWebhook;
};

} // namespace fourclip
