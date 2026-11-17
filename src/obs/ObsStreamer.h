#pragma once

#include "Engine.h"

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
    // false se nenhum destino iniciou; o motivo vai em `error`.
    bool start(QString *error);
    void stop();

private:
    struct Session;

    static void onStarted(void *data, calldata_t *params);
    static void onStopped(void *data, calldata_t *params);
    std::unique_ptr<Session> createSession(const StreamTarget &target, QString *error);
    void report(const QString &error);
    bool anyActive() const;

    QList<StreamTarget> m_targets;
    std::vector<std::unique_ptr<Session>> m_sessions;
    StateCallback m_onState;
};

} // namespace take
