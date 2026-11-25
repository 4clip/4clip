#include "DriveFolders.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrlQuery>

#include <utility>

namespace fourclip {

namespace {

const QString FolderMimeType = QStringLiteral("application/vnd.google-apps.folder");

DriveFolder folderOf(const QJsonObject &json)
{
    return {json.value(QStringLiteral("id")).toString(), json.value(QStringLiteral("name")).toString()};
}

CloudResult failureOf(const DriveResponse &response)
{
    if (response.hasTokenFailure())
        return CloudResult::failure(response.token.status, response.token.error);
    if (response.status == 0)
        return CloudResult::failure(CloudResult::Status::Retry, CloudMessage::of("DriveFolders",
            QT_TRANSLATE_NOOP("DriveFolders", "Sem conexão com o Google Drive: %1"), {response.networkError}));
    return CloudResult::failure(CloudResult::Status::Failed, CloudMessage::of("DriveFolders",
        QT_TRANSLATE_NOOP("DriveFolders", "O Google Drive respondeu %1."), {QString::number(response.status)}));
}

} // namespace

DriveFolders::DriveFolders(QNetworkAccessManager *network, AccessTokenSource *tokens, const GoogleEndpoints &endpoints,
    QObject *parent)
    : QObject(parent)
    , m_client({network, tokens, nullptr, nullptr})
    , m_api(endpoints.api)
{ }

QUrl DriveFolders::filesUrl(const QUrlQuery &query) const
{
    QUrl url = m_api;
    url.setPath(m_api.path() + QStringLiteral("/files"));
    url.setQuery(query);
    return url;
}

void DriveFolders::list(Listed done)
{
    const QUrlQuery query {{QStringLiteral("q"), QStringLiteral("mimeType='%1' and trashed=false").arg(FolderMimeType)},
        {QStringLiteral("fields"), QStringLiteral("files(id,name)")}, {QStringLiteral("orderBy"), QStringLiteral("name")},
        {QStringLiteral("pageSize"), QString::number(PageSize)}};
    m_client.send({"GET", filesUrl(query), {}, {}}, [done = std::move(done)](const DriveResponse &response) {
        if (!response.ok())
            return done({}, failureOf(response));
        QList<DriveFolder> folders;
        for (const QJsonValue &file : response.json().value(QStringLiteral("files")).toArray())
            folders.append(folderOf(file.toObject()));
        done(folders, {});
    });
}

void DriveFolders::create(const QString &name, Created done)
{
    const QJsonObject metadata {{QStringLiteral("name"), name}, {QStringLiteral("mimeType"), FolderMimeType}};
    const DriveCall call {"POST", filesUrl({{QStringLiteral("fields"), QStringLiteral("id,name")}}),
        {{"Content-Type", "application/json; charset=UTF-8"}}, QJsonDocument(metadata).toJson(QJsonDocument::Compact)};
    m_client.send(call, [done = std::move(done)](const DriveResponse &response) {
        const DriveFolder folder = folderOf(response.json());
        if (!response.ok() || folder.id.isEmpty())
            return done({}, failureOf(response));
        done(folder, {});
    });
}

} // namespace fourclip
