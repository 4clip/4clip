#include "ColorPickerController.h"

#include "Engine.h"
#include "FrameColor.h"
#include "InputModel.h"
#include "Logging.h"

namespace fourclip {

ColorPickerController::ColorPickerController(Engine *engine, const InputModel *inputs, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_inputs(inputs)
{
    Q_ASSERT(engine && inputs);
    connect(engine, &Engine::inputFrameReady, this, &ColorPickerController::onFrame);
}

bool ColorPickerController::available() const
{
    return m_engine && m_engine->supportsInputFrames();
}

void ColorPickerController::open(int inputId)
{
    if (!available() || !m_inputs->contains(inputId))
        return;
    m_input = inputId;
    m_waiting = true;
    m_failed = false;
    setFrame({});
    emit stateChanged();
    m_engine->requestInputFrame(inputId);
}

void ColorPickerController::pick(double x, double y)
{
    const QColor color = FrameColor::sample(m_frame, QPointF(x, y));
    if (m_input == NoInput || !color.isValid())
        return;
    qCDebug(lcSwitcher) << "Conta-gotas: input" << m_input << "cor" << color.name();
    emit picked(m_input, FrameColor::hex(color));
}

void ColorPickerController::close()
{
    if (m_input == NoInput && m_frame.isNull())
        return;
    m_input = NoInput;
    m_waiting = false;
    m_failed = false;
    setFrame({});
    emit stateChanged();
}

void ColorPickerController::onFrame(int input, const QImage &image)
{
    if (!m_waiting || input != m_input)
        return;
    m_waiting = false;
    m_failed = image.isNull();
    setFrame(image);
    emit stateChanged();
}

void ColorPickerController::setFrame(const QImage &image)
{
    const bool had = !m_frame.isNull();
    m_frame = image;
    if (had || !m_frame.isNull())
        emit frameChanged();
}

} // namespace fourclip
