#pragma once

#include "ApiTargets.h"

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QObject>

namespace take {

// O que a API mostra do switcher (pedido "state") e os eventos empurrados aos clientes.
// Cada evento só sai quando o seu conteúdo muda de fato; o formato está em docs/API.md.
class ApiState : public QObject
{
    Q_OBJECT

public:
    explicit ApiState(ApiTargets targets, QObject *parent = nullptr);

    // {program, preview, overlays[4], ftb, recording, streaming, multiCorder, replay,
    //  inputs:[{id, number, name, kind, state, signal?}], audio, transitions} (multiCorder, replay, audio
    //  e transitions só com os controladores; audio em ApiAudioState, transitions em ApiTransitionState)
    QJsonObject state() const;
    // Nomes dos eventos: program, preview, overlays, ftb, recording, streaming, multiCorder,
    // replay, inputs, audio, transitions.
    static QStringList eventNames();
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
    // Recalcula todos os eventos e emite os que mudaram.
    void refresh();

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
    // {id, number, name, kind, signal?} do input na linha `row` da grade (signal só nos Stream).
    QJsonObject inputAt(int row) const;
    // "program" (no ar, inclusive em overlay), "preview" ou "off": o tally do vMix.
    QString tally(int inputId) const;

    static const QList<Event> &events();

    ApiTargets m_targets;
    QHash<QString, QJsonObject> m_last;
};

} // namespace take
