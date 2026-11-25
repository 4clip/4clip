#include "PluginDraftRequests.h"

#include "Logging.h"
#include "PluginInput.h"

#include <algorithm>
#include <utility>

namespace fourclip {

PluginDraftRequests::PluginDraftRequests(Lookup lookup)
    : m_lookup(std::move(lookup))
{
    Q_ASSERT(m_lookup);
}

bool PluginDraftRequests::drawsDraft(const Input &draft) const
{
    if (!PluginInput::isValid(draft))
        return false;
    const Target target = m_lookup(PluginInput::pluginOf(draft));
    const plugin::InputType *type = typeOf(draft, target);
    return target.plugin && type && type->draftPreview;
}

bool PluginDraftRequests::showDraft(const Input &draft, Listener listener)
{
    clearDraft();
    if (!drawsDraft(draft))
        return false;
    const QString pluginId = PluginInput::pluginOf(draft);
    m_pluginId = pluginId;
    m_draftId = ++m_lastId;
    m_listener = std::move(listener);
    // O quadro pode chegar já aqui dentro (deliver), por isso o pedido é guardado antes.
    const plugin::Draft request{m_draftId, PluginInput::typeOf(draft), PluginInput::stateOf(draft)};
    if (m_lookup(pluginId).plugin->showDraft(request))
        return true;
    qCDebug(lcApp) << "Plugin sem prévia do rascunho:" << pluginId << request.typeId;
    reset();
    return false;
}

void PluginDraftRequests::clearDraft()
{
    if (m_pluginId.isEmpty())
        return;
    const Target target = m_lookup(m_pluginId);
    reset();
    if (target.plugin)
        target.plugin->clearDraft();
}

void PluginDraftRequests::deliver(const QString &pluginId, int draftId, const QString &imageFile)
{
    if (pluginId != m_pluginId || draftId != m_draftId || !m_listener.frame)
        return;
    const auto frame = m_listener.frame; // quem recebe pode trocar o pedido no meio
    frame(imageFile);
}

std::function<void()> PluginDraftRequests::forgetPlugin(const QString &pluginId)
{
    if (pluginId.isEmpty() || pluginId != m_pluginId)
        return {};
    const std::function<void()> ended = m_listener.ended;
    clearDraft();
    return ended;
}

const plugin::InputType *PluginDraftRequests::typeOf(const Input &draft, const Target &target) const
{
    if (!target.context)
        return nullptr;
    const QString typeId = PluginInput::typeOf(draft);
    const QList<plugin::InputType> &types = target.context->inputTypes();
    const auto it = std::find_if(types.cbegin(), types.cend(),
                                 [&](const plugin::InputType &type) { return type.typeId == typeId; });
    return it != types.cend() ? &*it : nullptr;
}

void PluginDraftRequests::reset()
{
    m_pluginId.clear();
    m_draftId = 0;
    m_listener = {};
}

} // namespace fourclip
