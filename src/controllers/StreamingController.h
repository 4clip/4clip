#pragma once

#include "EffectiveMix.h"
#include "Engine.h"
#include "SecretStore.h"
#include "StreamSettings.h"

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace take {

// Destinos de transmissão do preset (Configurações › Transmissão). As chaves vão para o cofre
// do sistema (SecretStore), nunca para o preset. Na hora de transmitir, monta os
// StreamTarget dos destinos ligados, ou explica o que falta.
class StreamingController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // [{id, enabled, service, server, quality, encoder, audioKbps, audioMix, watchUrl, name,
    //   effectiveServer, hasKey, problem, megabits, audioMixEffective}]; audioMixEffective é a
    //   mixagem que vai ao ar de fato (o Master se o bus escolhido está desligado).
    Q_PROPERTY(QVariantList destinations READ destinations NOTIFY changed)
    Q_PROPERTY(bool canAddDestination READ canAddDestination NOTIFY changed)
    Q_PROPERTY(double totalMegabits READ totalMegabits NOTIFY changed)
    Q_PROPERTY(int enabledCount READ enabledCount NOTIFY changed)
    Q_PROPERTY(bool reconnect READ reconnect WRITE setReconnect NOTIFY changed)
    Q_PROPERTY(bool recordWithStream READ recordWithStream WRITE setRecordWithStream NOTIFY changed)

public:
    explicit StreamingController(SecretStore *secrets, QObject *parent = nullptr);
    // `effectiveMix` resolve a mixagem escolhida em cada destino (bus desligado: Master).
    StreamingController(SecretStore *secrets, EffectiveMix effectiveMix, QObject *parent);

    void reset(const StreamSettings &settings);
    const StreamSettings &settings() const { return m_settings; }

    QVariantList destinations() const;
    bool canAddDestination() const { return m_settings.destinations.size() < StreamSettings::MaxDestinations; }
    double totalMegabits() const { return m_settings.totalMegabits(); }
    int enabledCount() const { return m_settings.enabledCount(); }
    bool reconnect() const { return m_settings.reconnect; }
    void setReconnect(bool on);
    bool recordWithStream() const { return m_settings.recordWithStream; }
    void setRecordWithStream(bool on);

    // service: "youtube" | "facebook" | "custom". Devolve o id, ou vazio se já há 3.
    Q_INVOKABLE QString addDestination(const QString &service);
    Q_INVOKABLE void removeDestination(const QString &id);
    // Troca os campos presentes em `fields` (os de StreamDestination::toMap, menos o id).
    // Um watchUrl que não é http/https é recusado: o endereço anterior fica. Vazio apaga.
    Q_INVOKABLE void updateDestination(const QString &id, const QVariantMap &fields);
    // Chave vazia apaga a chave guardada.
    Q_INVOKABLE void setKey(const QString &id, const QString &key);
    Q_INVOKABLE bool hasKey(const QString &id) const;
    // O texto serve como endereço público da transmissão? Vazio serve (o campo é opcional).
    Q_INVOKABLE bool acceptsWatchUrl(const QString &text) const;

    // Destinos ligados prontos para o motor. Vazio se não dá para transmitir; o motivo
    // (nenhum destino ligado, falta chave ou servidor) vai em `error`.
    QList<StreamTarget> targets(QString *error) const;

    void retranslate() { emit changed(); }
    // Os buses mudaram: a mixagem efetiva dos destinos pode ser outra.
    void mixesChanged() { emit changed(); }

signals:
    void changed();

private:
    StreamDestination *find(const QString &id);
    static QString displayName(const StreamDestination &destination);
    StreamTarget targetFor(const StreamDestination &destination) const;
    static QString secretKey(const QString &id);

    SecretStore *m_secrets = nullptr;
    EffectiveMix m_effectiveMix;
    StreamSettings m_settings;
};

} // namespace take
