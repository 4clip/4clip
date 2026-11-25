#pragma once

#include "Engine.h"

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class OutputController;

// Saúde da transmissão no rodapé: taxa de envio, quadros perdidos e um nível (bom / atenção /
// ruim) para o operador ver de relance se a saída está sofrendo; e o relógio da casa.
// O tempo no ar vem de OutputController.streamingTime; o formato, de App.formatLabel.
class OutputHealth : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    Q_PROPERTY(bool live READ live NOTIFY liveChanged)
    Q_PROPERTY(fourclip::OutputHealth::Level level READ level NOTIFY levelChanged)
    Q_PROPERTY(QString bitrateText READ bitrateText NOTIFY statsChanged)
    Q_PROPERTY(qint64 droppedFrames READ droppedFrames NOTIFY statsChanged)
    Q_PROPERTY(double droppedPercent READ droppedPercent NOTIFY statsChanged)
    Q_PROPERTY(QString clock READ clock NOTIFY clockChanged)

public:
    enum class Level { Idle, Good, Warning, Bad };
    Q_ENUM(Level)

    // Acima destas porcentagens de quadros perdidos a saída pede atenção / está ruim.
    static constexpr double WarningDroppedPercent = 1.0;
    static constexpr double BadDroppedPercent = 5.0;
    // Segundos seguidos sem enviar nada, com a transmissão ligada, para considerar ruim.
    // Tolera uma amostra vazia no começo e reconexões curtas.
    static constexpr int StalledSeconds = 3;

    OutputHealth(Engine *engine, OutputController *output, QObject *parent = nullptr);

    bool live() const;
    Level level() const { return m_level; }
    QString bitrateText() const;
    qint64 droppedFrames() const { return m_stats.droppedFrames; }
    double droppedPercent() const;
    QString clock() const { return m_clock; }

    static QString formatBitrate(double kbps);

signals:
    void liveChanged();
    void levelChanged();
    void statsChanged();
    void clockChanged();

private:
    void applyStats(const OutputStats &stats);
    void applyStreamingState();
    void setStats(const OutputStats &stats);
    void updateLevel();
    Level evaluateLevel() const;
    void refreshClock();

    QPointer<Engine> m_engine;
    OutputController *m_output = nullptr;
    OutputStats m_stats;
    int m_stalledSeconds = 0;
    Level m_level = Level::Idle;
    QString m_clock;
    QTimer m_clockTimer;
};

} // namespace fourclip
