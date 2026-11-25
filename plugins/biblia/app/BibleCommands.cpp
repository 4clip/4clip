#include "BibleCommands.h"

#include "Actions.h"
#include "BibleStore.h"
#include "LoadedVersions.h"
#include "PassageRules.h"
#include "ReadingHub.h"
#include "ReferenceParser.h"

#include <QStringList>

namespace fourclip::biblia {

namespace {

QString param(const QVariantMap &params, const QString &key)
{
    return params.value(key).toString().trimmed();
}

// Número inteiro ≥ 0; -1 se não é.
int numberParam(const QVariantMap &params, const QString &key)
{
    bool ok = false;
    const int value = param(params, key).toInt(&ok);
    return ok && value >= 0 ? value : -1;
}

} // namespace

BibleCommands::BibleCommands(ReadingHub *hub, LoadedVersions *versions, const BibleStore *store)
    : m_hub(hub)
    , m_versions(versions)
    , m_store(store)
{
    Q_ASSERT(hub && versions && store);
}

bool BibleCommands::run(const QString &actionId, InputId input, const QVariantMap &params)
{
    if (!acceptsInput(input))
        return false;
    if (actionId == Actions::Open || actionId == Actions::QueueAdd) {
        const Passage passage = passageOf(param(params, Actions::ReferenceParam), param(params, Actions::VersionParam));
        return actionId == Actions::Open ? m_hub->presentPassage(passage) : m_hub->enqueuePassage(passage);
    }
    if (actionId == Actions::QueueRemove)
        return m_hub->removeQueued(numberParam(params, Actions::IndexParam));
    if (actionId == Actions::QueueMove)
        return m_hub->moveQueued(numberParam(params, Actions::FromParam), numberParam(params, Actions::ToParam));
    if (actionId == Actions::Verse)
        return m_hub->jumpTo(m_hub->targetOf(input), numberParam(params, Actions::ValueParam));
    return false;
}

bool BibleCommands::handles(const QString &actionId)
{
    static const QStringList withParameters{Actions::Open, Actions::QueueAdd, Actions::QueueRemove,
                                            Actions::QueueMove, Actions::Verse};
    return withParameters.contains(actionId);
}

Passage BibleCommands::passageOf(const QString &reference, const QString &version)
{
    const QString id = versionIdOf(version);
    const auto loaded = m_versions->get(id);
    if (!loaded) {
        if (!id.isEmpty())
            m_versions->load(id); // a próxima chamada já acha
        return {};
    }
    const std::optional<ParsedReference> parsed = ReferenceParser::parse(reference, loaded->package.books());
    if (!parsed)
        return {};
    const QList<Verse> chapter = loaded->package.chapter(parsed->book, parsed->chapter);
    const auto range = parsed->isWholeChapter() ? PassageRules::wholeChapter(chapter)
                                                : PassageRules::snap(chapter, parsed->start, parsed->end);
    if (!range)
        return {};
    return {id, parsed->book, parsed->chapter, range->first, range->second};
}

QString BibleCommands::versionIdOf(const QString &wanted) const
{
    const QList<InstalledVersion> installed = m_store->installed();
    if (wanted.isEmpty()) {
        const QString reading = m_hub->reading().passage().version;
        if (!reading.isEmpty() && m_store->installedVersion(reading))
            return reading;
        return installed.isEmpty() ? QString() : installed.constFirst().info.id;
    }
    for (const InstalledVersion &version : installed) {
        if (version.info.id.compare(wanted, Qt::CaseInsensitive) == 0
            || version.info.abbreviation.compare(wanted, Qt::CaseInsensitive) == 0)
            return version.info.id;
    }
    return {};
}

bool BibleCommands::acceptsInput(InputId input) const
{
    return input == NoInput || m_hub->targetOf(input) != NoInput;
}

} // namespace fourclip::biblia
