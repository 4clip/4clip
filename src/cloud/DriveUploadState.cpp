#include "DriveUploadState.h"

namespace fourclip {

namespace {

const QString SessionKey = QStringLiteral("session");
const QString SizeKey = QStringLiteral("size");
const QString FileIdKey = QStringLiteral("fileId");

} // namespace

QJsonObject DriveUploadState::toJson() const
{
    QJsonObject json {{SessionKey, session.toString(QUrl::FullyEncoded)}, {SizeKey, size}};
    if (!fileId.isEmpty())
        json.insert(FileIdKey, fileId);
    return json;
}

DriveUploadState DriveUploadState::fromJson(const QJsonObject &json)
{
    DriveUploadState state;
    state.session = QUrl(json.value(SessionKey).toString(), QUrl::StrictMode);
    state.size = json.value(SizeKey).toInteger();
    state.fileId = json.value(FileIdKey).toString();
    return state;
}

} // namespace fourclip
