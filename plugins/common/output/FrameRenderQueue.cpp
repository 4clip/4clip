#include "FrameRenderQueue.h"

#include <utility>

namespace fourclip::plugincommon {

FrameRenderQueue::FrameRenderQueue(Deliver deliver, QObject *parent)
    : QObject(parent)
    , m_deliver(std::move(deliver))
{
    m_pool.setMaxThreadCount(1);
}

FrameRenderQueue::~FrameRenderQueue()
{
    m_pool.waitForDone();
}

void FrameRenderQueue::request(InputId input, Render render)
{
    if (!m_renders.contains(input))
        m_waiting.append(input);
    m_renders.insert(input, std::move(render));
    startNext();
}

void FrameRenderQueue::cancel(InputId input)
{
    m_waiting.removeAll(input);
    m_renders.remove(input);
    if (m_busy && m_drawing == input)
        ++m_ticket;
}

void FrameRenderQueue::startNext()
{
    if (m_busy || m_waiting.isEmpty())
        return;
    const InputId input = m_waiting.takeFirst();
    const Render render = m_renders.take(input);
    m_busy = true;
    m_drawing = input;
    const quint64 ticket = ++m_ticket;
    m_pool.start([this, input, ticket, render] {
        const QImage image = render();
        // Volta pela fila de eventos: o destrutor espera esta tarefa e o QObject descarta o
        // que ainda não foi entregue.
        QMetaObject::invokeMethod(this, [this, input, ticket, image] { finish(input, ticket, image); },
                                  Qt::QueuedConnection);
    });
}

void FrameRenderQueue::finish(InputId input, quint64 ticket, const QImage &image)
{
    m_busy = false;
    m_drawing = NoInput;
    if (ticket == m_ticket && m_deliver)
        m_deliver(input, image);
    startNext();
}

} // namespace fourclip::plugincommon
