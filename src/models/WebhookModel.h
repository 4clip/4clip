#pragma once

#include "Webhook.h"
#include "WebhookDelivery.h"

#include <QAbstractListModel>
#include <QDateTime>
#include <QList>
#include <QtQml/qqmlregistration.h>

#include <functional>
#include <optional>

namespace fourclip {

// Lista de Configurações › Webhooks: cada webhook e a última entrega dele.
class WebhookModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role {
        WebhookIdRole = Qt::UserRole + 1, // "id" é palavra reservada no QML
        NameRole,
        MethodRole, // "POST" | "PUT"
        UrlRole,
        EventsRole, // nomes técnicos
        LastCodeRole, // -1 sem entrega; 0 sem resposta; senão o código HTTP
        LastDurationMsRole, // -1 sem entrega
        LastWhenRole, // "Hoje 10:42" (WebhookTimes::shortWhen)
        StatusRole, // "active" | "failing" | "paused"
        ActiveRole,
        FailingRole, // ativo e a última entrega falhou de vez
        AutoPausedRole, // pausado sozinho depois de 3 falhas seguidas
    };

    explicit WebhookModel(std::function<QDateTime()> now, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_rows.size()); }
    QList<Webhook> webhooks() const;
    std::optional<Webhook> find(const QString &id) const;
    int rowOf(const QString &id) const;

    void setWebhooks(const QList<Webhook> &hooks);
    void append(const Webhook &hook);
    // Troca pelo id; notifica só os papéis que mudaram. false se o id não existe.
    bool replace(const Webhook &hook);
    void remove(const QString &id);
    // Entrega terminada (entregue ou falhou de vez) vira a "última entrega" do webhook.
    void setLastDelivery(const WebhookDelivery &delivery);
    // Textos de horário (idioma trocado, virada do dia).
    void refreshTimes();

signals:
    void countChanged();

private:
    struct Row
    {
        Webhook hook;
        bool hasLast = false;
        int lastCode = 0;
        qint64 lastDurationMs = 0;
        QDateTime lastAt;
        bool lastFailed = false;
    };

    static Row rowFor(const Webhook &hook);
    static QString status(const Row &row);
    static QList<int> changedRoles(const Row &before, const Row &after);
    void notify(int row, QList<int> roles);

    std::function<QDateTime()> m_now;
    QList<Row> m_rows;
};

} // namespace fourclip
