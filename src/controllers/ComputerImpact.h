#pragma once

#include "ImpactEstimate.h"

#include <QObject>
#include <QPointer>
#include <QString>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class InputModel;
class PerformanceTestController;
class RecordingController;
class StreamingController;
class VideoSettingsController;

// Cartão IMPACTO NO COMPUTADOR (Configurações › Vídeo): GPU e CPU estimadas para o formato do
// projeto a partir do último teste deste computador (conta em ImpactEstimate) e o que o projeto
// tem de fato: inputs, câmeras, destinos de transmissão, ISOs e disco por hora da gravação.
// Sem teste, hasEstimate é falso e GPU/CPU não têm número.
class ComputerImpact : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    Q_PROPERTY(bool hasEstimate READ hasEstimate NOTIFY changed)
    Q_PROPERTY(int gpuPercent READ gpuPercent NOTIFY changed)
    Q_PROPERTY(int cpuPercent READ cpuPercent NOTIFY changed)
    // ImpactEstimate::key: "comfortable", "moderate" ou "limit" (vazio sem estimativa).
    Q_PROPERTY(QString level READ level NOTIFY changed)
    Q_PROPERTY(int inputCount READ inputCount NOTIFY changed)
    Q_PROPERTY(int cameraCount READ cameraCount NOTIFY changed)
    Q_PROPERTY(int destinationCount READ destinationCount NOTIFY changed)
    Q_PROPERTY(int isoCount READ isoCount NOTIFY changed)
    // Gravação do program + ISOs, em GB por hora (o mesmo cálculo de Configurações › Gravação).
    Q_PROPERTY(double diskGigabytesPerHour READ diskGigabytesPerHour NOTIFY changed)

public:
    struct Services
    {
        const PerformanceTestController *test = nullptr;
        const VideoSettingsController *video = nullptr;
        const InputModel *inputs = nullptr;
        const StreamingController *streaming = nullptr;
        const RecordingController *recording = nullptr;
    };

    explicit ComputerImpact(const Services &services, QObject *parent = nullptr);

    bool hasEstimate() const { return m_state.hasEstimate; }
    int gpuPercent() const { return m_state.gpuPercent; }
    int cpuPercent() const { return m_state.cpuPercent; }
    QString level() const { return m_state.level; }
    int inputCount() const { return m_state.load.inputs; }
    int cameraCount() const { return m_state.load.cameras; }
    int destinationCount() const { return m_state.load.streamDestinations; }
    int isoCount() const { return m_state.load.isoInputs; }
    double diskGigabytesPerHour() const { return m_state.diskGigabytesPerHour; }

signals:
    void changed();

private:
    struct State
    {
        ProjectLoad load;
        bool hasEstimate = false;
        int gpuPercent = 0;
        int cpuPercent = 0;
        QString level;
        double diskGigabytesPerHour = 0.0;

        bool operator==(const State &other) const;
    };

    void watch();
    void refresh();
    State compute() const;
    ProjectLoad projectLoad() const;

    QPointer<const PerformanceTestController> m_test;
    QPointer<const VideoSettingsController> m_video;
    QPointer<const InputModel> m_inputs;
    QPointer<const StreamingController> m_streaming;
    QPointer<const RecordingController> m_recording;
    State m_state;
};

} // namespace fourclip
