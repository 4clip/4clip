#include "ObsGpuQueries.h"

namespace fourclip::ObsGpuQueries {

// Sem consultas de tempo da GPU neste módulo gráfico: o teste de desempenho mostra o tempo de
// GPU como indisponível (ObsGpuProfiler::averageMs negativo) e mede o resto normalmente.
unsigned create()
{
    return 0;
}

void destroy(unsigned) {}

void begin(unsigned) {}

void end() {}

quint64 elapsedNs(unsigned)
{
    return 0;
}

} // namespace fourclip::ObsGpuQueries
