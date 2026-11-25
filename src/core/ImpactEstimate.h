#pragma once

#include "FormatMeasurement.h"

#include <QList>
#include <QString>

#include <optional>

namespace fourclip {

// O que o projeto aberto pesa, além da imagem do program.
struct ProjectLoad
{
    int inputs = 0;
    int cameras = 0;            // câmeras e streams (InputKind::bringsLiveFrames): quadro novo
                                // a cada tique, decodificado ou capturado e subindo para a GPU
    int streamDestinations = 0; // cada destino tem o próprio encoder
    int isoInputs = 0;          // cada ISO do MultiCorder renderiza e codifica mais uma imagem
};

// Impacto no computador (Configurações › Vídeo): GPU e CPU estimadas para o formato do projeto,
// a partir do último teste de desempenho deste computador. Nada de número sem teste.
//
// A conta:
//   1. Amostra do teste: a de mesma altura do projeto e taxa mais próxima (1080p29,97 usa a de
//      1080p30; 1080p50, a de 1080p60). Sem a mesma altura (1440p, 576p, vertical), a de número
//      de pixels mais próximo, com o custo levado na proporção dos pixels (o custo do render e do
//      encoder cresce com largura × altura): 1440p sai da de 1080p × 1,78.
//   2. GPU base = tempo de GPU da amostra (FormatMeasurement::gpuCostMs) × escala de pixels ×
//      fps do projeto, em % de um segundo; CPU base = CPU da amostra × escala × fps do projeto /
//      fps da amostra. A CPU é a que o teste acrescentou ao 4clip aberto, não o uso total do
//      processo: o cartão diz "CPU extra".
//   3. Peso do projeto (multiplica as duas): 1 + 0,03 por input além dos 6 da cena de teste
//      + 0,05 por câmera ou stream + 0,15 por destino de transmissão + 0,35 por ISO do MultiCorder.
//   4. Limitado a 0–100 %. Nível pela GPU: ≥ 70 % no limite, ≥ 40 % moderado.
struct ImpactEstimate
{
    enum class Level { Comfortable, Moderate, Limit };

    static constexpr int TestSceneInputs = 6; // fundo, três caixas e duas imagens em transição
    static constexpr double InputWeight = 0.03;
    static constexpr double CameraWeight = 0.05;
    static constexpr double DestinationWeight = 0.15;
    static constexpr double IsoWeight = 0.35;
    static constexpr double ModerateFromPercent = 40.0;
    static constexpr double LimitFromPercent = 70.0;

    double gpuPercent = 0.0;
    double cpuPercent = 0.0;
    Level level = Level::Comfortable;

    static std::optional<ImpactEstimate> estimate(const QList<FormatMeasurement> &samples, const VideoFormat &format,
                                                  const ProjectLoad &load);
    static double projectWeight(const ProjectLoad &load);
    static Level levelFor(double gpuPercent);
    // "comfortable", "moderate", "limit" (o QML escolhe texto e cor).
    static QString key(Level level);
    // A amostra que vale para `format` (passo 1); nullptr se nenhuma válida.
    static const FormatMeasurement *closest(const QList<FormatMeasurement> &samples, const VideoFormat &format);
    // Quanto `format` tem de pixels por quadro a mais (ou a menos) que a amostra.
    static double pixelScale(const FormatMeasurement &sample, const VideoFormat &format);
};

} // namespace fourclip
