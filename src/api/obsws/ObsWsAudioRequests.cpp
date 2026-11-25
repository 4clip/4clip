#include "ObsWsAudioRequests.h"

#include "AudioModel.h"
#include "ObsWsNames.h"

#include <QJsonArray>

#include <algorithm>
#include <cmath>

namespace fourclip {

namespace {

const QString InputNameKey = QStringLiteral("inputName");
const QString InputUuidKey = QStringLiteral("inputUuid");
const QString InputMutedKey = QStringLiteral("inputMuted");
const QString VolumeMulKey = QStringLiteral("inputVolumeMul");
const QString VolumeDbKey = QStringLiteral("inputVolumeDb");
constexpr double DecibelsPerDecade = 20.0;

} // namespace

QString ObsWsAudioRequests::inputKind()
{
    return QStringLiteral("fourclip_audio_channel");
}

ObsWsAudioRequests::ObsWsAudioRequests(AudioModel *audio)
    : m_audio(audio)
{
}

void ObsWsAudioRequests::registerIn(ObsWsRequests &table)
{
    table.add(QStringLiteral("GetInputList"), ApiPermission::Read,
              [this](const ObsWsRequestData &data, const ObsWsCall &) { return list(data); });
    addForInput(table, QStringLiteral("GetInputMute"), ApiPermission::Read,
                [this](int row, const ObsWsRequestData &) { return mute(row); });
    addForInput(table, QStringLiteral("SetInputMute"), ApiPermission::Audio,
                [this](int row, const ObsWsRequestData &data) { return setMute(row, data); });
    addForInput(table, QStringLiteral("ToggleInputMute"), ApiPermission::Audio,
                [this](int row, const ObsWsRequestData &) { return toggleMute(row); });
    addForInput(table, QStringLiteral("GetInputVolume"), ApiPermission::Read,
                [this](int row, const ObsWsRequestData &) { return volume(row); });
    addForInput(table, QStringLiteral("SetInputVolume"), ApiPermission::Audio,
                [this](int row, const ObsWsRequestData &data) { return setVolume(row, data); });
}

void ObsWsAudioRequests::addForInput(ObsWsRequests &table, const QString &type, ApiPermission permission,
                                     RowHandler handler)
{
    table.add(type, permission, [this, handler](const ObsWsRequestData &data, const ObsWsCall &) {
        const ObsWsFound found = data.find(ObsWsNames::audioInputs(m_audio), InputNameKey, InputUuidKey);
        return found.failure ? *found.failure : handler(found.row, data);
    });
}

QJsonObject ObsWsAudioRequests::volumeFields(double db)
{
    return {{VolumeMulKey, std::pow(10.0, db / DecibelsPerDecade)}, {VolumeDbKey, db}};
}

QJsonObject ObsWsAudioRequests::inputFields(const AudioModel *audio, int row)
{
    const ObsWsNames names = ObsWsNames::audioInputs(audio);
    const ObsWsNames::Entry *entry = names.at(row);
    return entry ? QJsonObject{{InputNameKey, entry->name}, {InputUuidKey, entry->uuid}} : QJsonObject();
}

// Com inputKind de outro tipo, nenhuma: o 4clip só tem canais de áudio.
ObsWsResult ObsWsAudioRequests::list(const ObsWsRequestData &data) const
{
    QJsonArray inputs;
    const QString kind = data.value(QStringLiteral("inputKind")).toString();
    const QString ownKind = inputKind();
    const ObsWsNames names = ObsWsNames::audioInputs(m_audio);
    for (const ObsWsNames::Entry &entry : names.entries()) {
        if (!kind.isEmpty() && kind != ownKind)
            break;
        inputs.append(QJsonObject{
            {InputNameKey, entry.name},
            {InputUuidKey, entry.uuid},
            {QStringLiteral("inputKind"), ownKind},
            {QStringLiteral("unversionedInputKind"), ownKind},
            {QStringLiteral("inputKindCaps"), 0},
        });
    }
    return ObsWsResult::success({{QStringLiteral("inputs"), inputs}});
}

ObsWsResult ObsWsAudioRequests::mute(int row) const
{
    return ObsWsResult::success({{InputMutedKey, isMuted(row)}});
}

ObsWsResult ObsWsAudioRequests::setMute(int row, const ObsWsRequestData &data)
{
    if (auto invalid = data.checkBool(InputMutedKey))
        return *invalid;
    if (data.value(InputMutedKey).toBool() != isMuted(row))
        m_audio->toggleMute(row);
    return ObsWsResult::success();
}

ObsWsResult ObsWsAudioRequests::toggleMute(int row)
{
    m_audio->toggleMute(row);
    return mute(row);
}

ObsWsResult ObsWsAudioRequests::volume(int row) const
{
    return ObsWsResult::success(volumeFields(m_audio->data(m_audio->index(row), AudioModel::VolumeDbRole).toDouble()));
}

// Exatamente um dos dois campos. Volume 0 (mudo por volume no OBS) vira o mínimo do fader.
ObsWsResult ObsWsAudioRequests::setVolume(int row, const ObsWsRequestData &data)
{
    if (auto invalid = checkVolume(data))
        return *invalid;
    const double mul = data.value(VolumeMulKey).toDouble();
    const double db = data.has(VolumeDbKey) ? data.value(VolumeDbKey).toDouble()
                      : mul > 0.0           ? DecibelsPerDecade * std::log10(mul)
                                            : AudioModel::MinDb;
    m_audio->setVolume(row, std::clamp(db, AudioModel::MinDb, AudioModel::MaxDb));
    return ObsWsResult::success();
}

std::optional<ObsWsResult> ObsWsAudioRequests::checkVolume(const ObsWsRequestData &data) const
{
    const bool hasMul = data.has(VolumeMulKey);
    const bool hasDb = data.has(VolumeDbKey);
    if (hasMul && hasDb)
        return ObsWsResult::failure(ObsWs::RequestStatus::TooManyRequestFields,
                                    tr("Mande só um dos campos %1 ou %2.").arg(VolumeMulKey, VolumeDbKey));
    if (hasMul)
        return data.checkNumber(VolumeMulKey, 0.0, MaxVolumeMul);
    if (hasDb)
        return data.checkNumber(VolumeDbKey, MinVolumeDb, MaxVolumeDb);
    return ObsWsResult::failure(ObsWs::RequestStatus::MissingRequestField,
                                tr("Falta o campo %1 ou %2.").arg(VolumeMulKey, VolumeDbKey));
}

bool ObsWsAudioRequests::isMuted(int row) const
{
    return m_audio->data(m_audio->index(row), AudioModel::MutedRole).toBool();
}

} // namespace fourclip
