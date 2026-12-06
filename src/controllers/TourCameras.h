#pragma once

#include "TourSteps.h"

#include <QObject>

#include <functional>

namespace fourclip {

// Se há câmera ligada ao computador, para o tour decidir se a captura de tela faz o papel dela
// (TourSteps::Cameras). Guardado: só se pergunta de novo em refresh(), quando o tour começa, quando
// o diálogo "Adicionar input" abre e quando chega uma leitura nova das câmeras (no App, a sonda lê
// a lista guardada do CameraCatalog, sem enumerar nada). Antes do primeiro refresh(), conta como
// ligada (o caso comum).
class TourCameras : public QObject
{
    Q_OBJECT

public:
    // Pergunta ao motor se há alguma câmera agora.
    using Probe = std::function<bool()>;

    explicit TourCameras(Probe probe, QObject *parent = nullptr);

    TourSteps::Cameras state() const { return m_state; }
    void refresh();

signals:
    void changed();

private:
    Probe m_probe;
    TourSteps::Cameras m_state = TourSteps::Cameras::Connected;
};

} // namespace fourclip
