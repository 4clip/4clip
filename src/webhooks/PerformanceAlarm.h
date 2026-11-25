#pragma once

#include <QtGlobal>

namespace fourclip {

// Uma amostra de desempenho (1×/s, do motor).
struct PerformanceSample
{
    double fps = 0.0;
    double renderMs = 0.0;
    double cpuPercent = 0.0;
    double gpuPercent = 0.0;
    qint64 laggedFrames = 0; // total desde o início; crescer = o render não deu conta
};

// Decide quando avisar "performance.warning": CPU em 90% ou mais, ou quadros perdidos no
// render, por 3 amostras seguidas. Depois de avisar, só avisa de novo quando o desempenho
// voltou ao normal por 60 amostras (~1 min): um problema contínuo é um aviso, não 1 por segundo.
class PerformanceAlarm
{
public:
    static constexpr double CpuLimitPercent = 90.0;
    static constexpr int BadSamplesToWarn = 3;
    static constexpr int GoodSamplesToRearm = 60;

    // true quando esta amostra deve gerar o aviso.
    bool add(const PerformanceSample &sample);
    // Amostra de um momento em que a carga é de propósito (teste de desempenho): não conta
    // para o aviso e vira a nova base dos quadros perdidos.
    void ignore(const PerformanceSample &sample);

private:
    bool isBad(const PerformanceSample &sample) const;

    int m_badStreak = 0;
    int m_goodStreak = 0;
    bool m_armed = true;
    qint64 m_lastLagged = -1;
};

} // namespace fourclip
