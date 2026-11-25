#include "PluginOutputs.h"

#include "PluginInput.h"

namespace fourclip {

void PluginOutputs::setFrame(InputId input, const QString &owner, const QString &imageFile)
{
    claim(input, owner);
    m_frames.insert(input, imageFile);
}

void PluginOutputs::setPage(InputId input, const QString &owner, const BrowserSource &page)
{
    claim(input, owner);
    if (page.isEmpty())
        m_pages.remove(input);
    else
        m_pages.insert(input, page);
}

void PluginOutputs::adopt(const Input &input)
{
    const QString owner = input.kind == InputKind::Plugin ? PluginInput::pluginOf(input) : QString();
    const QString remembered = m_owners.value(input.id);
    if (owner.isEmpty() || (!remembered.isEmpty() && remembered != owner))
        forget(input.id);
    else
        m_owners.insert(input.id, owner);
}

void PluginOutputs::forget(InputId input)
{
    m_frames.remove(input);
    m_pages.remove(input);
    m_owners.remove(input);
}

// Dono desconhecido (o quadro chegou antes da cena) não apaga o que já se sabe.
void PluginOutputs::claim(InputId input, const QString &owner)
{
    const QString remembered = m_owners.value(input);
    if (!owner.isEmpty() && !remembered.isEmpty() && remembered != owner)
        forget(input);
    if (!owner.isEmpty())
        m_owners.insert(input, owner);
}

} // namespace fourclip
