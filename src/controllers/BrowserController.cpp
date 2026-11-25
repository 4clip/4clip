#include "BrowserController.h"

#include "Engine.h"
#include "InputModel.h"
#include "Logging.h"

namespace fourclip {

BrowserController::BrowserController(Engine *engine, const InputModel *inputs, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_inputs(inputs)
{
    Q_ASSERT(engine && inputs);
}

bool BrowserController::reload(int inputId)
{
    const Input *input = m_inputs->find(inputId);
    if (!input || input->kind != InputKind::Browser || !m_engine)
        return false;
    qCInfo(lcSwitcher) << "Recarregando a página do input" << inputId;
    m_engine->reloadBrowser(inputId);
    return true;
}

} // namespace fourclip
