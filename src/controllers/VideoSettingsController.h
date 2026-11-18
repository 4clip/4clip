#pragma once

#include "Project.h"

#include <QObject>
#include <QPointer>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace take {

class Engine;
class ExternalOutputController;
class InputModel;
class OutputController;

// Configurações › Vídeo e saída: resolução e FPS do preset. A troca vai ao motor
// (Engine::setVideoFormat), que refaz as fontes no tamanho novo sem reabrir o projeto; o
// formato só muda aqui quando o motor confirma (videoFormatChanged). Fica travado enquanto
// algo está no ar para o público: gravação, transmissão, telão ou saídas externas ligadas.
class VideoSettingsController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // {width, height, fps, label}
    Q_PROPERTY(QVariantMap format READ formatMap NOTIFY changed)
    // [{width, height}] e [fps], na ordem para mostrar.
    Q_PROPERTY(QVariantList resolutions READ resolutions CONSTANT)
    Q_PROPERTY(QVariantList frameRates READ frameRates CONSTANT)
    // Algo no ar (gravação, transmissão, telão, saída externa): o formato não pode mudar.
    Q_PROPERTY(bool locked READ locked NOTIFY lockedChanged)

public:
    struct Services
    {
        Engine *engine = nullptr;
        const InputModel *inputs = nullptr; // as fontes que o motor refaz no tamanho novo
        OutputController *output = nullptr;
        ExternalOutputController *externalOutputs = nullptr;
    };

    explicit VideoSettingsController(const Services &services, QObject *parent = nullptr);

    // Formato do projeto aberto (sem passar pelo motor: loadProject já o aplica).
    void reset(const VideoFormat &format);
    const VideoFormat &format() const { return m_format; }

    QVariantMap formatMap() const;
    QVariantList resolutions() const;
    QVariantList frameRates() const;
    bool locked() const { return m_locked; }

    // Formatos fora da lista e pedidos com algo no ar são ignorados.
    Q_INVOKABLE void setResolution(int width, int height);
    Q_INVOKABLE void setFrameRate(double fps);

signals:
    void changed();
    void lockedChanged();

private:
    void request(const VideoFormat &format);
    void refreshLocked();
    bool somethingOnAir() const;
    bool anyExternalOutputActive() const;
    void watchOutputs();

    QPointer<Engine> m_engine;
    const InputModel *m_inputs = nullptr;
    QPointer<OutputController> m_output;
    QPointer<ExternalOutputController> m_externalOutputs;
    VideoFormat m_format;
    bool m_locked = false;
};

} // namespace take
