#pragma once

#include "Engine.h"

#include <QElapsedTimer>
#include <QList>
#include <QString>

#include <obs.hpp>

#include <functional>
#include <memory>
#include <vector>

namespace take {

// Transmissão do program para vários destinos RTMP ao mesmo tempo. Cada destino tem
// saída e encoders próprios (qualidades diferentes). Reconexão automática da libobs.
class ObsStreamer
{
public:
    // Estado real: `active` = algum destino no ar. `error` preenchido quando um caiu
    // por falha. Atenção: pode vir de uma thread da libobs.
    using StateCallback = std::function<void(bool active, const QString &error)>;

    explicit ObsStreamer(StateCallback onState);
    ~ObsStreamer();
    ObsStreamer(const ObsStreamer &) = delete;
    ObsStreamer &operator=(const ObsStreamer &) = delete;

    void setTargets(QList<StreamTarget> targets);
    // Filtro da escala na GPU quando o destino tem outra resolução que a do program (o do preset,
    // ObsScaleFilter). Vale para a próxima transmissão.
    void setScaleType(obs_scale_type type) { m_scaleType = type; }
    // false se nenhum destino iniciou; o motivo vai em `error`.
    bool start(QString *error);
    void stop();
    // Taxa de envio e quadros perdidos somados dos destinos no ar. Não é const: a taxa é a
    // diferença de bytes desde a chamada anterior (o ObsEngine chama uma vez por segundo).
    OutputStats stats();
    bool active() const { return anyActive(); }

private:
    struct Session;

    static void onStarted(void *data, calldata_t *params);
    static void onStopped(void *data, calldata_t *params);
    std::unique_ptr<Session> createSession(const StreamTarget &target, QString *error);
    void report(const QString &error);
    bool anyActive() const;
    double sampleKbps(quint64 totalBytes);

    QList<StreamTarget> m_targets;
    obs_scale_type m_scaleType = OBS_SCALE_BICUBIC;
    std::vector<std::unique_ptr<Session>> m_sessions;
    StateCallback m_onState;
    quint64 m_lastTotalBytes = 0;
    QElapsedTimer m_sinceLastSample;
};

} // namespace take
