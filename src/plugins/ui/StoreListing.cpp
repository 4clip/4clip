#include "StoreListing.h"

#include "PackageNames.h"
#include "PluginTypes.h"

#include <QVariantMap>

namespace take::StoreListing {

using plugin::packages::PackageNames::compareVersions;

bool isCompatible(const store::StoreRelease &release)
{
    return release.apiMin <= plugin::ApiVersion && plugin::ApiVersion <= release.apiMax;
}

State stateOf(const store::StoreCatalogEntry &entry, const QString &installedVersion)
{
    const bool compatible = isCompatible(entry.latest);
    if (installedVersion.isEmpty())
        return compatible ? State::Available : State::Incompatible;
    if (entry.recalled.contains(installedVersion))
        return State::Recalled;
    if (compatible && compareVersions(entry.latest.version, installedVersion) > 0)
        return State::Update;
    return State::Installed;
}

QString stateName(State state)
{
    switch (state) {
    case State::Available:
        return QStringLiteral("available");
    case State::Installed:
        return QStringLiteral("installed");
    case State::Update:
        return QStringLiteral("update");
    case State::Recalled:
        return QStringLiteral("recalled");
    case State::Incompatible:
        break;
    }
    return QStringLiteral("incompatible");
}

QVariantList merge(const store::StoreCatalog &catalog, const Sources &sources)
{
    QVariantList result;
    for (const store::StoreCatalogEntry &entry : catalog.plugins) {
        const QString installed = sources.installedVersion(entry.id);
        result.append(QVariantMap{{QStringLiteral("id"), entry.id},
                                  {QStringLiteral("name"), entry.name},
                                  {QStringLiteral("summary"), entry.summary},
                                  {QStringLiteral("icon"), sources.resolveUrl(entry.icon)},
                                  {QStringLiteral("category"), entry.category},
                                  {QStringLiteral("publisher"), entry.publisher.name},
                                  {QStringLiteral("verified"), entry.publisher.verified},
                                  {QStringLiteral("version"), entry.latest.version},
                                  {QStringLiteral("size"), entry.latest.size},
                                  {QStringLiteral("releasedAt"), entry.latest.releasedAt},
                                  {QStringLiteral("installedVersion"), installed},
                                  {QStringLiteral("state"), stateName(stateOf(entry, installed))}});
    }
    return result;
}

} // namespace take::StoreListing
