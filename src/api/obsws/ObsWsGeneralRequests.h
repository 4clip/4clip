#pragma once

#include "ObsWsRequests.h"

#include <QCoreApplication>
#include <QPointer>

namespace fourclip {

class PerformanceStats;

// Pedidos gerais: GetVersion, GetStats, GetStudioModeEnabled (o 4clip sempre tem preview e
// program: é "studio mode" o tempo todo) e Sleep (que só vale num lote: o ObsWsBatch o executa;
// fora dele, 206 como no OBS).
class ObsWsGeneralRequests
{
    Q_DECLARE_TR_FUNCTIONS(ObsWsGeneralRequests)

public:
    ObsWsGeneralRequests(const ObsWsRequests *table, PerformanceStats *stats);

    void registerIn(ObsWsRequests &table);

private:
    ObsWsResult version() const;
    // Só o que o 4clip mede de verdade; campo que ele não tem fica de fora.
    ObsWsResult stats(const ObsWsCall &call) const;

    const ObsWsRequests *m_table = nullptr;
    QPointer<PerformanceStats> m_stats;
};

} // namespace fourclip
