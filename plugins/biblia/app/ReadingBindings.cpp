#include "ReadingBindings.h"

#include <algorithm>

namespace take::biblia {

QList<InputId> ReadingBindings::reset(const QList<plugin::InputRef> &refs)
{
    QList<InputId> gone = m_order;
    m_order.clear();
    m_bindings.clear();
    for (const plugin::InputRef &ref : refs) {
        m_order.append(ref.id);
        m_bindings.insert(ref.id, BibleBinding::fromState(ref.state));
        gone.removeAll(ref.id);
    }
    return gone;
}

void ReadingBindings::setStyle(InputId input, const DisplayStyle &style)
{
    if (m_bindings.contains(input))
        m_bindings[input].style = style;
}

std::optional<BibleReading> ReadingBindings::savedReading() const
{
    for (InputId input : m_order) {
        const QVariantMap saved = m_bindings.value(input).reading;
        if (!saved.isEmpty())
            return BibleReading::fromMap(saved);
    }
    return std::nullopt;
}

bool ReadingBindings::applyDraftAdds(BibleReading &reading)
{
    bool applied = false;
    for (InputId input : std::as_const(m_order)) {
        BibleBinding &binding = m_bindings[input];
        if (!binding.hasDraftAdds())
            continue;
        applied = true;
        for (const Passage &passage : std::as_const(binding.queueAdd))
            reading.enqueue(passage); // já na fila: fica onde está
        if (reading.open(binding.firstPassage, true) && binding.firstVerse > 0)
            reading.jumpToVerse(binding.firstVerse);
        binding.firstPassage = Passage();
        binding.firstVerse = 0;
        binding.queueAdd.clear();
    }
    return applied;
}

InputId ReadingBindings::targetOf(InputId input, const QList<InputId> &onAir) const
{
    if (input != NoInput)
        return m_bindings.contains(input) ? input : NoInput;
    const auto live = std::find_if(onAir.cbegin(), onAir.cend(), [this](InputId each) { return contains(each); });
    if (live != onAir.cend())
        return *live;
    return first();
}

} // namespace take::biblia
