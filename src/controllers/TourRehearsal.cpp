#include "TourRehearsal.h"

#include "InputsController.h"
#include "Logging.h"
#include "OverlayController.h"
#include "SwitcherController.h"

namespace take {

namespace {

constexpr int TitleOverlayChannel = 0; // "Overlay 1" na tela

// A câmera padrão do sistema, como a do projeto de exemplo.
QVariantMap sampleCamera()
{
    return {{QStringLiteral("settings"), QVariantMap{{QStringLiteral("device"), QStringLiteral("default")}}}};
}

} // namespace

TourRehearsal::TourRehearsal(Parts parts, QObject *parent)
    : QObject(parent)
    , m_parts(parts)
{
    Q_ASSERT(parts.inputs && parts.switcher && parts.overlays);
}

void TourRehearsal::playBefore(TourSteps::Step step)
{
    m_camera = NoInput;
    m_title = NoInput;
    for (int index = 0; index < step; ++index) {
        const auto earlier = TourSteps::Step(index);
        if (TourSteps::isAction(earlier))
            play(earlier);
    }
    qCInfo(lcApp) << "Tour: ações feitas até o passo" << int(step) + 1;
}

void TourRehearsal::play(TourSteps::Step step)
{
    switch (step) {
    case TourSteps::AddCamera:
        m_camera = addSample(InputKind::Camera, sampleCamera());
        break;
    case TourSteps::AddTitle:
        m_title = addSample(InputKind::Title, {{QStringLiteral("slideTitle"), tr("Nome do pregador")}});
        break;
    case TourSteps::CameraToPreview:
        m_parts.switcher->selectPreview(m_camera);
        break;
    case TourSteps::CameraToProgram:
        m_parts.switcher->cut();
        break;
    case TourSteps::TitleOverlay:
        m_parts.overlays->toggle(TitleOverlayChannel, m_title);
        break;
    default:
        break;
    }
}

// Rascunho padrão do tipo (como o diálogo abre) com o que o operador preencheria.
InputId TourRehearsal::addSample(InputKind::Value kind, const QVariantMap &filled)
{
    QVariantMap draft = m_parts.inputs->newDraft(kind);
    for (auto field = filled.cbegin(); field != filled.cend(); ++field)
        draft.insert(field.key(), field.value());
    const InputId added = m_parts.inputs->add(draft);
    if (added == NoInput)
        qCWarning(lcApp) << "Tour: input de exemplo recusado:" << m_parts.inputs->lastError();
    return added;
}

} // namespace take
