#include "UploadJob.h"

#include <QFileInfo>
#include <QUuid>

#include <algorithm>
#include <array>

namespace fourclip {

namespace {

constexpr std::array<qint64, 5> RetryDelaysMs {30'000, 120'000, 600'000, 1'800'000, 3'600'000};

const QString IdKey = QStringLiteral("id");
const QString FileKey = QStringLiteral("file");
const QString SizeKey = QStringLiteral("size");
const QString KindKey = QStringLiteral("kind");
const QString DestinationKey = QStringLiteral("destination");
const QString PresetKey = QStringLiteral("preset");
const QString RecordedKey = QStringLiteral("recordedAt");
const QString StateKey = QStringLiteral("state");
const QString SentKey = QStringLiteral("bytesSent");
const QString ResumeKey = QStringLiteral("resume");
const QString AttemptsKey = QStringLiteral("attempts");
const QString RestartsKey = QStringLiteral("restarts");
const QString NextKey = QStringLiteral("nextAttemptAt");
const QString ErrorKey = QStringLiteral("error");
const QString LocationKey = QStringLiteral("location");
const QString ConfirmedKey = QStringLiteral("confirmedAt");
const QString LocalDeletedKey = QStringLiteral("localDeleted");

const std::array<QString, 3> KindNames {QStringLiteral("program"), QStringLiteral("iso"), QStringLiteral("replay")};
const std::array<QString, 5> StateNames {QStringLiteral("pending"), QStringLiteral("uploading"),
    QStringLiteral("paused"), QStringLiteral("uploaded"), QStringLiteral("failed")};

template <typename Enum, std::size_t N>
Enum fromName(const std::array<QString, N> &names, const QString &name, Enum fallback)
{
    const auto it = std::find(names.cbegin(), names.cend(), name);
    return it == names.cend() ? fallback : static_cast<Enum>(it - names.cbegin());
}

QString dateText(const QDateTime &time)
{
    return time.isValid() ? time.toString(Qt::ISODateWithMs) : QString();
}

QJsonObject locationJson(const CloudLocation &location)
{
    return {{QStringLiteral("provider"), location.provider}, {QStringLiteral("container"), location.container},
        {QStringLiteral("path"), location.path}, {QStringLiteral("link"), location.link}};
}

CloudLocation locationFrom(const QJsonObject &json)
{
    return {json.value(QStringLiteral("provider")).toString(), json.value(QStringLiteral("container")).toString(),
        json.value(QStringLiteral("path")).toString(), json.value(QStringLiteral("link")).toString()};
}

} // namespace

UploadJob UploadJob::create(const QString &filePath, qint64 size, Kind kind, const QString &destinationId)
{
    UploadJob job;
    job.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    job.filePath = filePath;
    job.size = size;
    job.kind = kind;
    job.destinationId = destinationId;
    return job;
}

bool UploadJob::isReady(const QDateTime &now) const
{
    if (state != State::Pending && state != State::Paused)
        return false;
    return !nextAttemptAt.isValid() || nextAttemptAt <= now;
}

qint64 UploadJob::retryDelayMs(int attempt)
{
    const auto index = static_cast<std::size_t>(std::clamp<int>(attempt - 1, 0, RetryDelaysMs.size() - 1));
    return RetryDelaysMs.at(index);
}

QString UploadJob::kindName(Kind kind)
{
    return KindNames.at(static_cast<std::size_t>(kind));
}

QString UploadJob::stateName(State state)
{
    return StateNames.at(static_cast<std::size_t>(state));
}

QString UploadJob::fileName() const
{
    return QFileInfo(filePath).fileName();
}

QJsonObject UploadJob::toJson() const
{
    return {
        {IdKey, id},
        {FileKey, filePath},
        {SizeKey, size},
        {KindKey, KindNames.at(static_cast<std::size_t>(kind))},
        {DestinationKey, destinationId},
        {PresetKey, presetName},
        {RecordedKey, dateText(recordedAt)},
        {StateKey, StateNames.at(static_cast<std::size_t>(state))},
        {SentKey, bytesSent},
        {ResumeKey, resumeState},
        {AttemptsKey, attempts},
        {RestartsKey, restarts},
        {NextKey, dateText(nextAttemptAt)},
        {ErrorKey, error.toJson()},
        {LocationKey, locationJson(location)},
        {ConfirmedKey, dateText(confirmedAt)},
        {LocalDeletedKey, localDeleted},
    };
}

std::optional<UploadJob> UploadJob::fromJson(const QJsonObject &json)
{
    UploadJob job;
    job.id = json.value(IdKey).toString();
    job.filePath = json.value(FileKey).toString();
    if (job.id.isEmpty() || job.filePath.isEmpty())
        return std::nullopt;
    job.size = json.value(SizeKey).toInteger();
    job.kind = fromName(KindNames, json.value(KindKey).toString(), Kind::Program);
    job.destinationId = json.value(DestinationKey).toString();
    job.presetName = json.value(PresetKey).toString();
    job.recordedAt = QDateTime::fromString(json.value(RecordedKey).toString(), Qt::ISODateWithMs);
    job.state = fromName(StateNames, json.value(StateKey).toString(), State::Pending);
    job.bytesSent = json.value(SentKey).toInteger();
    job.resumeState = json.value(ResumeKey).toObject();
    job.attempts = json.value(AttemptsKey).toInt();
    job.restarts = json.value(RestartsKey).toInt();
    job.nextAttemptAt = QDateTime::fromString(json.value(NextKey).toString(), Qt::ISODateWithMs);
    job.error = CloudMessage::fromJson(json.value(ErrorKey));
    job.location = locationFrom(json.value(LocationKey).toObject());
    job.confirmedAt = QDateTime::fromString(json.value(ConfirmedKey).toString(), Qt::ISODateWithMs);
    job.localDeleted = json.value(LocalDeletedKey).toBool();
    return job;
}

} // namespace fourclip
