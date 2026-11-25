#include "PluginRundownCues.h"

#include "Logging.h"
#include "PluginRegistry.h"

namespace fourclip {

namespace {

RundownCue cueFrom(const QVariantMap &map)
{
    RundownCue cue;
    cue.action = map.value(QStringLiteral("action")).toString();
    cue.params = map.value(QStringLiteral("params")).toMap();
    cue.key = map.value(QStringLiteral("key")).toString();
    cue.label = map.value(QStringLiteral("label")).toString();
    return cue;
}

} // namespace

PluginRundownCues::PluginRundownCues(PluginRegistry *registry)
    : m_registry(registry)
{
}

QList<RundownCue> PluginRundownCues::offers(InputId input) const
{
    if (!m_registry)
        return {};
    const QString queryId = m_registry->inputInfo(input).value(QStringLiteral("rundownCues")).toString();
    if (queryId.isEmpty())
        return {};
    const std::optional<QVariantMap> answer = m_registry->query(queryId, {{QStringLiteral("input"), input}});
    if (!answer)
        return {};
    QList<RundownCue> result;
    for (const QVariant &value : answer->value(QStringLiteral("cues")).toList()) {
        const RundownCue cue = cueFrom(value.toMap());
        if (cue.key.isEmpty() || cue.label.isEmpty() || cue.isEmpty() || !m_registry->action(cue.action))
            continue;
        result.append(cue);
    }
    return result;
}

// O registro recusa ação de um plugin para o input de outro (PluginContext::owns).
bool PluginRundownCues::run(InputId input, const RundownCue &cue)
{
    if (!m_registry || cue.isEmpty())
        return false;
    const bool ran = m_registry->runActionWith(cue.action, input, cue.params);
    if (!ran)
        qCInfo(lcSwitcher) << "Programação: o plugin recusou" << cue.action << "no input" << input;
    return ran;
}

} // namespace fourclip
