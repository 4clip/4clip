#pragma once

#include "Engine.h"

#include <QObject>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// Números da barra superior (FPS, tempo de render, CPU, GPU), vindos do motor.
class PerformanceStats : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    Q_PROPERTY(double fps READ fps NOTIFY changed)
    Q_PROPERTY(double renderMs READ renderMs NOTIFY changed)
    Q_PROPERTY(double cpu READ cpu NOTIFY changed)
    Q_PROPERTY(double gpu READ gpu NOTIFY changed)

public:
    explicit PerformanceStats(Engine *engine, QObject *parent = nullptr);

    double fps() const { return m_fps; }
    double renderMs() const { return m_renderMs; }
    double cpu() const { return m_cpu; }
    double gpu() const { return m_gpu; }

signals:
    void changed();

private:
    double m_fps = 0.0;
    double m_renderMs = 0.0;
    double m_cpu = 0.0;
    double m_gpu = 0.0;
};

} // namespace fourclip
