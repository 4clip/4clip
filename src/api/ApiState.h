#pragma once

#include "ApiEndpoint.h"
#include "ApiTargets.h"

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QObject>

namespace fourclip {

// O que a API mostra do switcher (pedido "state") e os eventos empurrados aos clientes.
// Cada evento só sai quando o seu conteúdo muda de fato; o formato está em docs/API.md.
class ApiState : public QObject
{
    Q_OBJECT

public:
    explicit ApiState(ApiTargets targets, QObject *parent = nullptr);

    // {project, host, httpPort, wsPort, program, preview, overlays[OverlayChannelCount], ftb, recording, streaming,
    //  multiCorder, replay, inputs:[{id, number, name, kind, state, signal?, reason?}], audio, transitions,
    //  e os estados de plugins ativos ("hymnal")} (multiCorder, replay, audio e transitions só
    //  com os controladores; audio em ApiAudioState, transitions em ApiTransitionState)
    QJsonObject state() const;
    // {project, host, httpPort, wsPort}: também no hello. Porta null = servidor desligado.
    QJsonObject identity() const;
    // Nomes dos eventos: project, program, preview, overlays, ftb, recording, streaming,
    // multiCorder, replay, inputs, audio, transitions (mais um por estado de plugin, "hymnal").
    static QStringList eventNames();
    // Campo do state ou evento do próprio 4clip: nenhum plugin publica estado com esse nome.
    static bool isReservedKey(const QString &key);

    // O preset foi renomeado: evento "project" se o nome mudou.
    void setProject(const QString &name);
    // Um preset foi aberto: evento "project" sempre, mesmo com o nome igual (outro preset com o
    // mesmo nome, ou o mesmo reaberto: os inputs podem ser outros).
    void projectOpened(const QString &name);
    // IP, portas ligadas e nome do computador (ApiController), para o hello e o state.
    void setEndpoint(const ApiEndpoint &endpoint);
    // Evento publicado por um plugin ativo ("hymn.changed"): vai aos clientes como está, com o
    // nome declarado (sempre com ponto, então nunca colide com os do switcher). Não entra no state.
    void publishExternal(const QString &name, const QJsonObject &data);

signals:
    void eventOccurred(const QString &name, const QJsonObject &data);

private:
    using Producer = QJsonObject (ApiState::*)() const;
    struct Event
    {
        QString name;
        Producer producer;
    };

    void watchControllers();
    void watchInputs();
    void watchAudio();
    void watchPlugins();
    // Um evento por estado de plugin que mudou, com o nome da chave: {"hymnal": {...} | null}.
    void refreshPluginStates();
    // Recalcula todos os eventos e emite os que mudaram.
    void refresh();

    QJsonObject projectData() const;
    QJsonObject programData() const;
    QJsonObject previewData() const;
    QJsonObject overlaysData() const;
    QJsonObject ftbData() const;
    QJsonObject recordingData() const;
    QJsonObject streamingData() const;
    QJsonObject multiCorderData() const;
    QJsonObject replayData() const;
    void watchCaptures();
    QJsonObject inputsData() const;
    QJsonObject audioData() const;
    QJsonObject transitionsData() const;
    QJsonValue overlayList() const;
    // {id, number, name, kind, signal?, reason?} do input na linha `row` da grade (signal só nos
    // Stream; reason só quando signal é "failed").
    QJsonObject inputAt(int row) const;
    // "program" (no ar, inclusive em overlay), "preview" ou "off": o tally do vMix.
    QString tally(int inputId) const;

    static const QList<Event> &events();

    QJsonObject pluginStates() const;

    ApiTargets m_targets;
    QHash<QString, QJsonObject> m_last;
    QJsonObject m_lastPluginStates;
    QString m_project;
    ApiEndpoint m_endpoint;
};

} // namespace fourclip
