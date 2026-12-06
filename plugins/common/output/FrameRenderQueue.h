#pragma once

#include "InputId.h"

#include <QHash>
#include <QImage>
#include <QList>
#include <QObject>
#include <QThreadPool>

#include <functional>

namespace fourclip::plugincommon {

// Desenha os quadros dos inputs de um plugin fora da thread do Qt e entrega cada um de volta nela.
// Um desenho por vez, numa thread só deste dono: quem desenha pode usar um cache sem trava (o
// SlideRenderer guarda a imagem de fundo). Pedido novo de um input que ainda espera substitui o
// anterior: o operador que passa três estrofes depressa espera só pela última, e a ordem do que
// chega ao ar é sempre a dos pedidos.
class FrameRenderQueue : public QObject
{
    Q_OBJECT

public:
    using Render = std::function<QImage()>;
    using Deliver = std::function<void(InputId input, const QImage &image)>;

    explicit FrameRenderQueue(Deliver deliver, QObject *parent = nullptr);
    // Espera o desenho em andamento: ele pode usar objetos do dono.
    ~FrameRenderQueue() override;

    void request(InputId input, Render render);
    // Esquece o pedido do input e descarta o desenho dele que estiver em andamento.
    void cancel(InputId input);
    bool isIdle() const { return !m_busy && m_waiting.isEmpty(); }

private:
    void startNext();
    void finish(InputId input, quint64 ticket, const QImage &image);

    Deliver m_deliver;
    QThreadPool m_pool;
    QList<InputId> m_waiting;         // na ordem dos pedidos
    QHash<InputId, Render> m_renders; // o pedido mais novo de cada input que espera
    InputId m_drawing = NoInput;
    quint64 m_ticket = 0; // o desenho em andamento; cancel o invalida
    bool m_busy = false;
};

} // namespace fourclip::plugincommon
