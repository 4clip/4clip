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

    // {program, preview, overlays[4], ftb, recording, streaming, inputs:[{id, number, name, kind, state}]}
    QJsonObject state() const;
    // Nomes dos eventos: program, preview, overlays, ftb, recording, streaming, inputs.
    static QStringList eventNames();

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
    // Recalcula todos os eventos e emite os que mudaram.
    void refresh();

    QJsonObject programData() const;
    QJsonObject previewData() const;
    QJsonObject overlaysData() const;
    QJsonObject ftbData() const;
    QJsonObject recordingData() const;
    QJsonObject streamingData() const;
    QJsonObject inputsData() const;
    QJsonValue overlayList() const;
    // {id, number, name, kind} do input na linha `row` da grade.
    QJsonObject inputAt(int row) const;
    // "program" (no ar, inclusive em overlay), "preview" ou "off": o tally do vMix.
    QString tally(int inputId) const;

    static const QList<Event> &events();

    ApiTargets m_targets;
    QHash<QString, QJsonObject> m_last;
};

} // namespace take
