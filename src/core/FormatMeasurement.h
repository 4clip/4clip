#pragma once

#include "Project.h"

#include <QString>
#include <QVariantMap>

namespace fourclip {

// Medida de um formato no teste de desempenho (Configurações › Vídeo): quanto o computador gasta
// para fazer um quadro de uma cena de teste carregada naquele formato, e quanto processador.
// O motor mede; as faixas e as contas ficam em PerformanceRating e ImpactEstimate.
struct FormatMeasurement
{
    static constexpr double FpsTolerance = 0.5; // 29,97 roda "a 30"
    VideoFormat format;
    // Tempo médio que um quadro do formato custa ao vídeo, em ms: o maior entre o tempo de GPU da
    // cena (gpuMs) e o quanto a thread de vídeo da libobs ficou mais lenta com o teste (render,
    // conversão e cópia para o encoder). É o gargalo; vai para o veredito, comparado ao tempo de
    // um quadro (1000 / fps).
    double frameCostMs = 0.0;
    // Só o tempo de GPU da cena de teste por quadro, em ms (perfilador de fontes da libobs, com
    // consultas de tempo da GPU). Negativo: não medido (resultado antigo ou driver sem suporte).
    double gpuMs = -1.0;
    // Processador a mais que o teste usou, em % do computador inteiro, já na taxa do formato.
    double cpuPercent = 0.0;
    // Quadros feitos durante a medida e quantos atrasaram (render) ou foram pulados (encoder).
    qint64 frames = 0;
    qint64 droppedFrames = 0;
    // Cadência em que o teste rodou de fato (a do program; o canvas do teste segue o program).
    // 0 = desconhecida (resultado antigo).
    double measuredFps = 0.0;
    // O encoder da gravação ficou ligado durante a medida inteira. Falso: mediu só o render.
    bool encoded = true;

    // A taxa do formato passa da que rodou: o custo por quadro é medido, mas nada saiu a essa
    // taxa (ex.: 1080p60 com o program em 30). O cartão marca como estimado.
    bool isExtrapolated() const { return measuredFps > 0.0 && format.fps > measuredFps + FpsTolerance; }
    // O que conta como GPU na estimativa de impacto: gpuMs, ou frameCostMs se não foi medido.
    double gpuCostMs() const { return gpuMs >= 0.0 ? gpuMs : frameCostMs; }

    // Chaves: width, height, fps, frameCostMs, gpuMs, cpuPercent, frames, droppedFrames,
    // measuredFps, encoded. Sem gpuMs = não medido; sem encoded = codificou (resultados antigos).
    QVariantMap toMap() const;
    // Mapa sem largura, altura ou fps válidos devolve formato 0×0 (isValid() falso).
    static FormatMeasurement fromMap(const QVariantMap &map);
    bool isValid() const { return format.width > 0 && format.height > 0 && format.fps > 0; }

    // Nome curto do formato para o operador: "720p30", "1080p60", "4K 30".
    static QString formatName(const VideoFormat &format);
};

} // namespace fourclip
