#pragma once

#include <QVariantMap>

namespace fourclip {

// Como a janela principal está dividida, guardado no preset. Proporções (0 a 1), para valer
// em qualquer tamanho de tela; Auto (< 0) = o 4clip decide pelo espaço disponível.
struct WorkspaceLayout
{
    static constexpr double Auto = -1.0;

    // Altura da faixa de cima (monitores + mixer) em relação à área entre topo e rodapé.
    static constexpr double MinTopFraction = 0.25;
    static constexpr double MaxTopFraction = 0.80;
    // Largura do mixer em relação à faixa de cima.
    static constexpr double MinMixerFraction = 0.12;
    static constexpr double MaxMixerFraction = 0.40;
    // No automático, a grade de inputs fica com pelo menos isto da altura (e um mínimo em px).
    static constexpr double AutoMinGridFraction = 0.38;
    static constexpr double AutoMinGridPixels = 260.0;

    double topFraction = Auto;
    double mixerFraction = Auto;

    bool operator==(const WorkspaceLayout &) const = default;

    // Altura da faixa de cima no automático: o que os monitores querem pela largura, sem
    // roubar o mínimo da grade.
    static double autoTopHeight(double totalHeight, double wantedHeight);
    // Proporção válida (dentro dos limites) ou Auto se `fraction` < 0.
    static double clampTop(double fraction);
    static double clampMixer(double fraction);

    // Chaves: topFraction, mixerFraction (ausente ou < 0 = automático).
    QVariantMap toMap() const;
    static WorkspaceLayout fromMap(const QVariantMap &map);
};

} // namespace fourclip
