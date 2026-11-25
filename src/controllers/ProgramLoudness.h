#pragma once

#include "Engine.h"

#include <QObject>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// Loudness do program em LUFS (EBU R128), para o operador de som acertar o volume da
// transmissão (referência das plataformas: cerca de -14 LUFS). Mostra a curta (3 s), que é
// estável para ler; a momentânea (400 ms) fica disponível para medidores mais rápidos.
// Os valores chegam arredondados a 0,1 LU: o NOTIFY só sai quando o número exibido muda.
class ProgramLoudness : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    Q_PROPERTY(bool hasSignal READ hasSignal NOTIFY changed)
    Q_PROPERTY(double shortTerm READ shortTerm NOTIFY changed)
    Q_PROPERTY(double momentary READ momentary NOTIFY changed)
    Q_PROPERTY(fourclip::ProgramLoudness::Range range READ range NOTIFY changed)
    Q_PROPERTY(double target READ target CONSTANT)
    Q_PROPERTY(double lowBelow READ lowBelow CONSTANT)
    Q_PROPERTY(double highAbove READ highAbove CONSTANT)

public:
    enum class Range { Silent, Low, Good, High };
    Q_ENUM(Range)

    // Abaixo disto é silêncio (porta absoluta da EBU R128).
    static constexpr double SilenceLufs = -70.0;
    // Faixa boa para transmissão, em volta do alvo das plataformas.
    static constexpr double LowBelowLufs = -20.0;
    static constexpr double HighAboveLufs = -10.0;
    static constexpr double TargetLufs = -14.0;

    explicit ProgramLoudness(Engine *engine, QObject *parent = nullptr);

    bool hasSignal() const { return m_shortTerm > SilenceLufs; }
    double shortTerm() const { return m_shortTerm; }
    double momentary() const { return m_momentary; }
    Range range() const { return rangeOf(m_shortTerm); }
    double target() const { return TargetLufs; }
    double lowBelow() const { return LowBelowLufs; }
    double highAbove() const { return HighAboveLufs; }

    static Range rangeOf(double lufs);

signals:
    void changed();

private:
    void apply(double momentaryLufs, double shortTermLufs);
    static double displayValue(double lufs);

    QPointer<Engine> m_engine;
    double m_shortTerm;
    double m_momentary;
};

} // namespace fourclip
