#include "StoreDetailsView.h"

#include "PluginPermissions.h"

namespace fourclip::StoreDetailsView {

namespace {

QVariantList howTo(const QList<store::StoreUsageStep> &steps)
{
    QVariantList result;
    for (const store::StoreUsageStep &step : steps)
        result.append(QVariantMap{{QStringLiteral("title"), step.title}, {QStringLiteral("text"), step.text}});
    return result;
}

QVariantList permissions(const QList<store::StorePermission> &items)
{
    QVariantList result;
    for (const store::StorePermission &item : items)
        result.append(QVariantMap{{QStringLiteral("permission"), item.permission},
                                  {QStringLiteral("text"), PluginPermissions::describe(item.permission)},
                                  {QStringLiteral("reason"), item.reason}});
    return result;
}

QVariantList screenshots(const QList<store::StoreScreenshot> &items, const std::function<QUrl(const QUrl &)> &resolve)
{
    QVariantList result;
    for (const store::StoreScreenshot &item : items) {
        const QUrl url = resolve(item.url);
        if (!url.isEmpty())
            result.append(QVariantMap{{QStringLiteral("url"), url}, {QStringLiteral("caption"), item.caption}});
    }
    return result;
}

QVariantList versions(const QList<store::StoreVersion> &items)
{
    QVariantList result;
    for (const store::StoreVersion &item : items)
        result.append(QVariantMap{{QStringLiteral("version"), item.version},
                                  {QStringLiteral("releasedAt"), item.releasedAt},
                                  {QStringLiteral("channel"), item.channel},
                                  {QStringLiteral("notes"), item.notes},
                                  {QStringLiteral("recalled"), item.recalled}});
    return result;
}

} // namespace

QVariantMap toMap(const store::StorePluginDetails &details, const std::function<QUrl(const QUrl &)> &resolveUrl)
{
    return {{QStringLiteral("id"), details.id},
            {QStringLiteral("name"), details.name},
            {QStringLiteral("summary"), details.summary},
            {QStringLiteral("description"), details.description},
            {QStringLiteral("icon"), resolveUrl(details.icon)},
            {QStringLiteral("category"), details.category},
            {QStringLiteral("publisher"), details.publisher.name},
            {QStringLiteral("publisherSite"), details.publisher.site},
            {QStringLiteral("verified"), details.publisher.verified},
            {QStringLiteral("howTo"), howTo(details.howTo)},
            {QStringLiteral("permissions"), permissions(details.permissions)},
            {QStringLiteral("fourclipMin"), details.compatibility.fourclipMin},
            {QStringLiteral("platforms"), details.compatibility.platforms},
            {QStringLiteral("requirements"), details.compatibility.requirements},
            {QStringLiteral("screenshots"), screenshots(details.screenshots, resolveUrl)},
            {QStringLiteral("versions"), versions(details.versions)},
            {QStringLiteral("latestVersion"), details.latest ? details.latest->version : QString()},
            {QStringLiteral("size"), details.latest ? details.latest->size : qint64(0)}};
}

} // namespace fourclip::StoreDetailsView
