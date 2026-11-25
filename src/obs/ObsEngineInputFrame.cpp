#include "ObsEngineParts.h"
#include "ObsInputFrame.h"

#include <QMetaObject>

namespace fourclip {

namespace {

// Maior que a miniatura da grade: o operador mira num ponto pequeno do fundo.
const QSize InputFrameSize(960, 540);

} // namespace

// Conta-gotas do chroma key: o quadro sai na hora, mas a resposta vai depois de voltar ao laço
// de eventos, como o contrato do Engine pede (quem pediu já guardou o pedido).
void ObsEngine::requestInputFrame(InputId input)
{
    const QImage frame = ObsInputFrame::capture(m_obs->scenes.contentScene(input), InputFrameSize);
    QMetaObject::invokeMethod(
        this, [this, input, frame] { emit inputFrameReady(input, frame); }, Qt::QueuedConnection);
}

} // namespace fourclip
