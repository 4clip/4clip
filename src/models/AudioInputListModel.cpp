#include "AudioInputListModel.h"

#include "AudioChannel.h"

#include <algorithm>

namespace fourclip {

AudioInputListModel::AudioInputListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int AudioInputListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_rows.size());
}

QVariant AudioInputListModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return {};
    const Row &row = m_rows.at(index.row());
    switch (role) {
    case DeviceIdRole: return row.kind == KindDefault ? DefaultAudioDevice : row.device.id;
    case Qt::DisplayRole:
    case NameRole: return row.device.name;
    case InputsRole: return row.device.inputs;
    case BuiltInRole: return row.device.builtIn;
    case KindRole: return int(row.kind);
    case LevelDbRole: return row.levelDb;
    case HasSoundRole: return hasSound(row);
    case SilentRole: return m_nowMs - (row.lastSoundMs < 0 ? m_sinceMs : row.lastSoundMs) >= SilenceMs;
    default: return {};
    }
}

QHash<int, QByteArray> AudioInputListModel::roleNames() const
{
    return {
        {DeviceIdRole, "deviceId"}, {NameRole, "name"},       {InputsRole, "inputs"},
        {BuiltInRole, "builtIn"},   {KindRole, "kind"},       {LevelDbRole, "levelDb"},
        {HasSoundRole, "hasSound"}, {SilentRole, "silent"},
    };
}

void AudioInputListModel::setDevices(const QList<AudioInputDevice> &devices, const AudioInputDevice &missing,
                                     qint64 nowMs)
{
    beginResetModel();
    m_rows.clear();
    m_nowMs = nowMs;
    m_sinceMs = nowMs;
    if (!missing.id.isEmpty())
        m_rows.append({missing, KindMissing});
    const auto standard = std::find_if(devices.cbegin(), devices.cend(), [](const auto &d) { return d.isDefault; });
    m_rows.append({standard != devices.cend() ? *standard : AudioInputDevice(), KindDefault});
    for (const AudioInputDevice &device : devices)
        m_rows.append({device, KindDevice});
    endResetModel();
}

void AudioInputListModel::setLevels(const QList<AudioDeviceLevel> &levels, qint64 nowMs)
{
    m_nowMs = nowMs;
    for (Row &row : m_rows) {
        const auto level = std::find_if(levels.cbegin(), levels.cend(), [&](const AudioDeviceLevel &each) {
            return !row.device.id.isEmpty() && each.device == row.device.id;
        });
        if (level != levels.cend())
            applyLevel(row, level->peakDb);
    }
    if (!m_rows.isEmpty())
        emit dataChanged(index(0), index(int(m_rows.size()) - 1), {LevelDbRole, HasSoundRole, SilentRole});
}

void AudioInputListModel::applyLevel(Row &row, double db) const
{
    row.levelDb = db;
    if (db > SoundDb)
        row.lastSoundMs = m_nowMs;
}

bool AudioInputListModel::hasSound(const Row &row) const
{
    return row.lastSoundMs >= 0 && m_nowMs - row.lastSoundMs < SoundHoldMs;
}

void AudioInputListModel::sortBySound()
{
    beginResetModel();
    std::stable_sort(m_rows.begin(), m_rows.end(), [this](const Row &a, const Row &b) {
        const int rankA = rank(a) * 2 + (hasSound(a) ? 0 : 1);
        const int rankB = rank(b) * 2 + (hasSound(b) ? 0 : 1);
        return rankA < rankB;
    });
    endResetModel();
}

// Aparelho do canal que sumiu e a entrada padrão ficam sempre no topo, nessa ordem.
int AudioInputListModel::rank(const Row &row)
{
    switch (row.kind) {
    case KindMissing: return 0;
    case KindDefault: return 1;
    case KindDevice: break;
    }
    return 2;
}

} // namespace fourclip
