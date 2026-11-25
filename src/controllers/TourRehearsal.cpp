#include "TourRehearsal.h"

#include "InputModel.h"
#include "InputsController.h"
#include "Logging.h"
#include "OverlayController.h"
#include "SwitcherController.h"
#include "TourCameras.h"

namespace fourclip {

namespace {

constexpr int TitleOverlayChannel = 0; // "Overlay 1" na tela

// A câmera padrão do sistema, como a do projeto de exemplo.
QVariantMap sampleCamera()
{
    return {{QStringLiteral("settings"), QVariantMap{{QStringLiteral("device"), QStringLiteral("default")}}}};
}

} // namespace

// O nome de exemplo é traduzido; fica aqui (e não no namespace anônimo) por causa do tr().
QVariantMap TourRehearsal::sampleTitle() const
{
    return {{QStringLiteral("slideTitle"), tr("Nome do pregador")}};
}

TourRehearsal::TourRehearsal(Parts parts, QObject *parent)
    : QObject(parent)
    , m_parts(parts)
{
    Q_ASSERT(parts.inputs && parts.switcher && parts.overlays && parts.model && parts.cameras);
    connect(parts.switcher, &SwitcherController::transitioningChanged, this, &TourRehearsal::readinessChanged);
}

void TourRehearsal::playBefore(TourSteps::Step step)
{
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
        addCamera();
        break;
    case TourSteps::AddTitle:
        addSample(InputKind::Title, sampleTitle());
        break;
    case TourSteps::CameraToPreview:
        cameraToPreview();
        break;
    case TourSteps::CameraToProgram:
        cameraToProgram();
        break;
    case TourSteps::TitleOverlay:
        titleToOverlay();
        break;
    default:
        break;
    }
}

bool TourRehearsal::canPlay(TourSteps::Step step) const
{
    const bool usesSwitcher = step == TourSteps::CameraToPreview || step == TourSteps::CameraToProgram;
    return !usesSwitcher || !m_parts.switcher->transitioning();
}

void TourRehearsal::cameraToPreview()
{
    const InputId camera = firstCamera();
    if (camera != NoInput)
        m_parts.switcher->selectPreview(camera);
}

// Com outro input no preview (o título, por exemplo), o CUT poria ele no ar: a câmera vai antes.
// Com uma transição em andamento, o CUT completaria a dela (canPlay já esconde o botão).
void TourRehearsal::cameraToProgram()
{
    if (!canPlay(TourSteps::CameraToProgram))
        return;
    const InputId camera = firstCamera();
    if (camera == NoInput)
        return;
    m_parts.switcher->selectPreview(camera);
    if (m_parts.switcher->previewId() == camera)
        m_parts.switcher->cut();
}

// toggle desligaria o canal se o título já estivesse nele.
void TourRehearsal::titleToOverlay()
{
    const InputId title = firstTitle();
    if (title != NoInput && m_parts.overlays->channels()[TitleOverlayChannel] != title)
        m_parts.overlays->toggle(TitleOverlayChannel, title);
}

InputId TourRehearsal::firstCamera()
{
    for (InputKind::Value kind : TourSteps::cameraKinds(m_parts.cameras->state())) {
        const InputId found = m_parts.model->firstOfKind(kind);
        if (found != NoInput)
            return found;
    }
    return addCamera();
}

// A câmera padrão do sistema ou, sem câmera ligada, a captura da primeira tela.
InputId TourRehearsal::addCamera()
{
    const InputKind::Value kind = TourSteps::cameraKind(m_parts.cameras->state());
    return addSample(kind, kind == InputKind::Screen ? sampleScreen() : sampleCamera());
}

QVariantMap TourRehearsal::sampleScreen() const
{
    const QVariantList screens = m_parts.inputs->devices(InputKind::Screen);
    const QVariantMap first = screens.value(0).toMap();
    return {{QStringLiteral("settings"), QVariantMap{{QStringLiteral("display"), first.value(QStringLiteral("id"))}}},
            {QStringLiteral("sourceLabel"), first.value(QStringLiteral("name"))}};
}

InputId TourRehearsal::firstTitle()
{
    const InputId found = m_parts.model->firstOfKind(InputKind::Title);
    return found != NoInput ? found : addSample(InputKind::Title, sampleTitle());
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

} // namespace fourclip
