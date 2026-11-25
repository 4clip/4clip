#pragma once

#include "FormatMeasurement.h"

#include <QString>

namespace fourclip {

// Veredito do teste de desempenho para um formato, pela carga medida.
//
// Carga = custo de um quadro / tempo de um quadro (1000 / fps), em %: quanto da cadência do
// formato a GPU e a thread de vídeo ficaram ocupadas com a cena de teste (render + encoder).
//   < 35 %  Com muita folga     sobra para efeitos, mais câmeras e saídas
//   < 60 %  Com folga           o uso normal de um evento cabe
//   < 85 %  Aguenta, sem sobra  funciona, mas um efeito a mais pode perder quadros
//   ≥ 85 %  Não recomendado     perto de perder quadros
// Quadros perdidos durante a medida pioram o veredito mesmo com a carga baixa (a carga é média e
// esconde picos): mais de 0,5 % dos quadros = no máximo "Aguenta, sem sobra"; mais de 2 % = "Não
// recomendado". Um ou dois quadros isolados não contam (numa medida de ~150 quadros, um só já
// passaria de 0,5 %, e um soluço do sistema não diz quanto o computador aguenta).
namespace PerformanceRating {

enum class Headroom {
    Plenty,         // Com muita folga
    Comfortable,    // Com folga
    Tight,          // Aguenta, sem sobra
    NotRecommended, // Não recomendado
};

inline constexpr double PlentyBelowPercent = 35.0;
inline constexpr double ComfortableBelowPercent = 60.0;
inline constexpr double TightBelowPercent = 85.0;
inline constexpr double TightDropRatio = 0.005;
inline constexpr double NotRecommendedDropRatio = 0.02;
inline constexpr qint64 MinDroppedFrames = 3;

// Carga do formato da amostra, em % do tempo de um quadro (pode passar de 100).
double loadPercent(const FormatMeasurement &sample);
Headroom rate(const FormatMeasurement &sample);

// "plenty", "comfortable", "tight", "notRecommended" (o QML escolhe texto e cor por ela).
QString key(Headroom headroom);

} // namespace PerformanceRating

} // namespace fourclip
