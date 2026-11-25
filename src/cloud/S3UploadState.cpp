#include "S3UploadState.h"

#include <QJsonArray>

#include <algorithm>

namespace fourclip {

namespace {

const QString KeyKey = QStringLiteral("key");
const QString UploadIdKey = QStringLiteral("uploadId");
const QString PartSizeKey = QStringLiteral("partSize");
const QString PartsKey = QStringLiteral("parts");
const QString NumberKey = QStringLiteral("n");
const QString EtagKey = QStringLiteral("etag");
const QString SizeKey = QStringLiteral("size");

} // namespace

qint64 S3UploadState::confirmedBytes() const
{
    qint64 total = 0;
    for (const S3Part &part : parts)
        total += part.size;
    return total;
}

int S3UploadState::partNumberAt(qint64 offset) const
{
    if (partSize <= 0 || offset < 0 || offset % partSize != 0)
        return 0;
    return static_cast<int>(offset / partSize) + 1;
}

void S3UploadState::confirm(const S3Part &part)
{
    if (part.number < 1)
        return;
    parts.resize(std::min<qsizetype>(parts.size(), part.number - 1));
    if (parts.size() == part.number - 1)
        parts.append(part);
}

void S3UploadState::adoptServerParts(QList<S3Part> serverParts, qint64 fileSize)
{
    std::sort(serverParts.begin(), serverParts.end(), [](const S3Part &a, const S3Part &b) { return a.number < b.number; });
    parts.clear();
    qint64 offset = 0;
    for (const S3Part &part : std::as_const(serverParts)) {
        const bool next = part.number == parts.size() + 1;
        const bool fullOrLast = part.size == partSize || (part.size > 0 && offset + part.size == fileSize);
        if (!next || !fullOrLast || offset + part.size > fileSize)
            break;
        parts.append(part);
        offset += part.size;
    }
}

QJsonObject S3UploadState::toJson() const
{
    QJsonArray list;
    for (const S3Part &part : parts)
        list.append(QJsonObject {{NumberKey, part.number}, {EtagKey, QString::fromUtf8(part.etag)}, {SizeKey, part.size}});
    return {{KeyKey, key}, {UploadIdKey, uploadId}, {PartSizeKey, partSize}, {PartsKey, list}};
}

S3UploadState S3UploadState::fromJson(const QJsonObject &json)
{
    S3UploadState state;
    state.key = json.value(KeyKey).toString();
    state.uploadId = json.value(UploadIdKey).toString();
    state.partSize = json.value(PartSizeKey).toInteger();
    for (const QJsonValue &value : json.value(PartsKey).toArray()) {
        const QJsonObject part = value.toObject();
        state.confirm({part.value(NumberKey).toInt(), part.value(EtagKey).toString().toUtf8(),
            part.value(SizeKey).toInteger()});
    }
    return state;
}

} // namespace fourclip
