#pragma once

#include "Webhook.h"
#include "WebhookCatalog.h"
#include "WebhookDelivery.h"
#include "WebhookStore.h"
#include "WebhookTriggers.h"

#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <functional>

class QSettings;

namespace fourclip {

class InputModel;
class SecretStore;
class TrainingMode;
class WebhookDeliveryLog;
class WebhookDeliveryModel;
class WebhookDispatcher;
class WebhookModel;
class WebhookScheduler;
class WebhookSender;
class WebhookTester;

// Configurações › Webhooks (App.webhooks): cadastro, seleção, entregas recentes, teste,
// reenvio, segredo, e a publicação dos eventos (WebhookEventSource → publish) para os
// webhooks que os assinam. Pausa sozinho um webhook depois de 3 entregas seguidas que
// falharam todas as tentativas (se autoPause). A validação dos rascunhos da tela é daqui.
//
// Por que a API pública passa de 20 membros: é a fachada das duas telas (lista e diálogo) para
// o QML. A lógica mora nas peças: Webhook (validação), WebhookStore (QSettings e cofre),
// WebhookDispatcher (fila e tentativas), WebhookDeliveryLog (histórico) e WebhookEvents (catálogo).
class WebhookController : public QObject, public WebhookTriggers
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_MOC_INCLUDE("WebhookModel.h")
    Q_MOC_INCLUDE("WebhookDeliveryModel.h")

    Q_PROPERTY(fourclip::WebhookModel *hooks READ hooks CONSTANT)
    // Entregas recentes do webhook escolhido.
    Q_PROPERTY(fourclip::WebhookDeliveryModel *deliveries READ deliveries CONSTANT)
    Q_PROPERTY(QString selectedId READ selectedId WRITE setSelectedId NOTIFY selectedIdChanged)
    // O escolhido sem segredos: {id, name, method, url, events, retries, backoff, timeoutSeconds,
    // autoPause, active, autoPaused, headers [{name}]}; vazio se nenhum.
    Q_PROPERTY(QVariantMap selected READ selected NOTIFY selectedChanged)
    // Grupos de eventos traduzidos, com os dos plugins ativos (WebhookCatalog::groups).
    Q_PROPERTY(QVariantList catalog READ catalog NOTIFY catalogChanged)
    // Eventos que podem sair agora (do 4clip e dos plugins ativos). A lista marca os outros.
    Q_PROPERTY(QStringList availableEvents READ availableEvents NOTIFY catalogChanged)
    Q_PROPERTY(int maxDeliveries READ maxDeliveries CONSTANT)
    Q_PROPERTY(int retentionDays READ retentionDays CONSTANT)
    Q_PROPERTY(int autoPauseFailures READ autoPauseFailures CONSTANT)
    // Opções do diálogo, do domínio (Webhook): {retries, defaultRetries, timeouts, defaultTimeout,
    // growingDelays, fixedDelay (segundos), maxHeaders}.
    Q_PROPERTY(QVariantMap choices READ choices CONSTANT)
    // Nome de cada webhook por id (os gatilhos mostram o nome e notam um webhook apagado).
    Q_PROPERTY(QVariantMap names READ names NOTIFY namesChanged)

public:
    static constexpr int AutoPauseFailures = 3;

    struct Parts
    {
        QSettings *settings = nullptr;
        SecretStore *secrets = nullptr;
        InputModel *inputs = nullptr;
        WebhookScheduler *scheduler = nullptr;
        QString historyFile; // vazio = histórico só na memória
        std::function<QString()> projectName;
        QString fourclipVersion;
    };

    explicit WebhookController(Parts parts, QObject *parent = nullptr);
    ~WebhookController() override;

    WebhookModel *hooks() const { return m_hooks; }
    WebhookDeliveryModel *deliveries() const;
    QString selectedId() const { return m_selectedId; }
    void setSelectedId(const QString &id);
    QVariantMap selected() const;
    QVariantList catalog() const;
    QStringList availableEvents() const { return m_catalog.availableNames(); }
    static int maxDeliveries();
    static int retentionDays();
    static int autoPauseFailures() { return AutoPauseFailures; }
    static QVariantMap choices();
    QVariantMap names() const;

    // Rascunho de um webhook novo com os padrões e um segredo novo (chave "secret").
    Q_INVOKABLE QVariantMap blank() const;
    // Rascunho para editar: o webhook com os valores dos cabeçalhos (sem o segredo: secret(id)).
    Q_INVOKABLE QVariantMap webhook(const QString &id) const;
    // Motivo de o rascunho não servir (traduzido); vazio se está bom.
    Q_INVOKABLE QString problem(const QVariantMap &draft) const;
    // Id do webhook criado; vazio se o rascunho não serve. "secret" no rascunho é usado se vier.
    Q_INVOKABLE QString add(const QVariantMap &draft);
    // Não muda active (use setActive). "secret" não vazio troca o segredo.
    Q_INVOKABLE bool update(const QString &id, const QVariantMap &draft);
    Q_INVOKABLE void remove(const QString &id);
    // Reativar zera a contagem de falhas e tira o aviso de pausa automática.
    Q_INVOKABLE void setActive(const QString &id, bool on);
    // Evento "test" com payload de exemplo, uma tentativa, mesmo pausado; fica no histórico.
    Q_INVOKABLE bool sendTest(const QString &id);
    // Teste com o rascunho do diálogo (antes de criar); não fica no histórico.
    Q_INVOKABLE bool sendDraftTest(const QVariantMap &draft);
    // Reenvia o mesmo corpo (mesmo "id" de entrega) como uma entrega nova no histórico. Só
    // entregas terminadas (WebhookDelivery::canResend) e com o webhook ativo.
    Q_INVOKABLE bool resend(const QString &deliveryKey);
    Q_INVOKABLE QString secret(const QString &id) const;
    // Troca o segredo na hora (para a API e o app mobile). O diálogo não usa: lá o segredo novo
    // (generateSecret) fica no rascunho e só vale ao salvar; Cancelar mantém o atual.
    Q_INVOKABLE QString regenerateSecret(const QString &id);
    Q_INVOKABLE QString generateSecret() const;
    // Envelope de exemplo do evento, como seria enviado agora (JSON com recuo).
    Q_INVOKABLE QString examplePayload(const QString &event) const;
    Q_INVOKABLE bool contains(const QString &id) const;
    Q_INVOKABLE QString nameOf(const QString &id) const;

    // Evento detectado (WebhookEventSource::occurred): vai para os webhooks ativos que o assinam.
    void publish(const QString &event, const QJsonObject &data);
    // Eventos declarados pelos plugins ativos (o catálogo muda junto).
    void setExternalEvents(const QList<ExternalWebhookEvent> &events);
    // Evento publicado por um plugin: só sai se estiver entre os declarados (nunca um do 4clip).
    void publishExternal(const QString &event, const QJsonObject &data);
    bool isExternalEvent(const QString &event) const { return m_catalog.isExternal(event); }
    // O idioma mudou: catálogo e horários são texto traduzido.
    void retranslate();
    // Modo treino: nenhum evento sai (nem gatilho); o "Enviar teste" continua valendo.
    void setTrainingMode(TrainingMode *training);

    bool hasWebhook(const QString &webhookId) const override { return contains(webhookId); }
    bool sendTrigger(const QString &webhookId, InputId input, Trigger::When when) override;

signals:
    void selectedIdChanged();
    void selectedChanged();
    void catalogChanged();
    void namesChanged();
    // Resultado de "Enviar teste": webhookId vazio para o teste do rascunho.
    void testFinished(const QString &webhookId, bool ok, const QString &message);

private:
    WebhookDelivery newDelivery(const QString &webhookId, const QString &event, const QJsonObject &data) const;
    void enqueue(const QString &webhookId, const QString &event, const QJsonObject &data);
    void onTestFinished(const WebhookDelivery &delivery, const QString &message);
    void onFinished(const WebhookDelivery &delivery);
    void countFailure(const WebhookDelivery &delivery);
    void pauseAutomatically(Webhook hook);
    void store(const Webhook &hook);
    void selectFallback();
    void loadLastDeliveries();
    QStringList subscribedEvents() const;
    // Mudou? O catálogo também (Igreja mostra os órfãos): só então catalogChanged.
    QVariantList orphanEvents() const;

    WebhookStore m_store;
    WebhookCatalog m_catalog;
    InputModel *m_inputs = nullptr;
    QPointer<TrainingMode> m_training;
    WebhookScheduler *m_scheduler = nullptr;
    std::function<QString()> m_projectName;
    QString m_fourclipVersion;
    WebhookModel *m_hooks = nullptr;
    WebhookDeliveryLog *m_log = nullptr;
    WebhookSender *m_sender = nullptr;
    WebhookDispatcher *m_dispatcher = nullptr;
    WebhookTester *m_tester = nullptr;
    QHash<QString, int> m_failures; // entregas seguidas que falharam de vez, por webhook
    QString m_selectedId;
};

} // namespace fourclip
