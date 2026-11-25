#pragma once

#include "Project.h"

#include <QObject>
#include <QPointer>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class Engine;
class InputModel;
class OnAirWatch;

// Configurações › Vídeo e saída: formato (resolução, FPS, espaço e faixa de cor) e processamento
// (redimensionamento, decodificação por hardware) do preset. As trocas vão ao motor
// (Engine::setVideoFormat, setVideoProcessing), que refaz as fontes sem reabrir o projeto; o valor
// só muda aqui quando o motor confirma (videoFormatChanged, videoProcessingChanged). Fica travado enquanto algo está
// no ar para o público: gravação, transmissão, telão ou saídas externas ligadas.
class VideoSettingsController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // {width, height, fps, label, colorSpace: "rec709" | "rec601", colorRange: "limited" | "full"}
    Q_PROPERTY(QVariantMap format READ formatMap NOTIFY changed)
    // [{width, height}] e [fps], na ordem para mostrar.
    Q_PROPERTY(QVariantList resolutions READ resolutions CONSTANT)
    Q_PROPERTY(QVariantList frameRates READ frameRates CONSTANT)
    // {scaleQuality: "bicubic" | "bilinear" | "lanczos", hardwareDecoding}
    Q_PROPERTY(QVariantMap processing READ processingMap NOTIFY processingChanged)
    // Placa de vídeo que o motor usa; vazio quando ele não sabe.
    Q_PROPERTY(QString gpuName READ gpuName NOTIFY gpuNameChanged)
    // Algo no ar (gravação, transmissão, telão, saída externa): formato e processamento não mudam.
    Q_PROPERTY(bool locked READ locked NOTIFY lockedChanged)

public:
    struct Services
    {
        Engine *engine = nullptr;
        const InputModel *inputs = nullptr; // as fontes que o motor refaz
        const OnAirWatch *onAir = nullptr;  // o mesmo do AppPreferencesController (fechar o 4clip)
    };

    explicit VideoSettingsController(const Services &services, QObject *parent = nullptr);

    // Formato e processamento do projeto aberto (sem passar pelo motor: loadProject já os aplica).
    void reset(const VideoFormat &format);
    void resetProcessing(const VideoProcessing &processing);
    const VideoFormat &format() const { return m_format; }
    const VideoProcessing &processing() const { return m_processing; }

    QVariantMap formatMap() const;
    QVariantList resolutions() const;
    QVariantList frameRates() const;
    QVariantMap processingMap() const;
    QString gpuName() const;
    bool locked() const;

    // Formatos fora da lista, nomes desconhecidos e pedidos com algo no ar são ignorados.
    Q_INVOKABLE void setResolution(int width, int height);
    Q_INVOKABLE void setFrameRate(double fps);
    // Trocar a cor refaz o vídeo da libobs como o formato, mas as fontes continuam.
    Q_INVOKABLE void setColorSpace(const QString &name);
    Q_INVOKABLE void setColorRange(const QString &name);
    Q_INVOKABLE void setScaleQuality(const QString &name);
    Q_INVOKABLE void setHardwareDecoding(bool on);

    // O nome da GPU do motor simulado é traduzido.
    void retranslate() { emit gpuNameChanged(); }

signals:
    void changed();
    void processingChanged();
    void gpuNameChanged();
    void lockedChanged();

private:
    bool canRequest(const char *what) const;
    void request(const VideoFormat &format);
    void request(const VideoProcessing &processing);

    QPointer<Engine> m_engine;
    const InputModel *m_inputs = nullptr;
    const OnAirWatch *m_onAir = nullptr;
    VideoFormat m_format;
    VideoProcessing m_processing;
};

} // namespace fourclip
