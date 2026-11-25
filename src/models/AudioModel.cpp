#include "AudioModel.h"

#include <algorithm>
#include <cmath>

namespace fourclip {

AudioModel::AudioModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int AudioModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_strips.size());
}

QVariant AudioModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return {};

    const Strip &strip = m_strips.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case NameRole: return strip.channel.name;
    case VolumeDbRole: return strip.channel.volumeDb;
    case LevelLeftRole: return strip.levelLeftDb;
    case LevelRightRole: return strip.levelRightDb;
    case MutedRole: return strip.channel.muted;
    case MixesRole: return int(strip.channel.mixes);
    case MasterRole: return strip.channel.master;
    default: return {};
    }
}

QHash<int, QByteArray> AudioModel::roleNames() const
{
    return {
        {NameRole, "name"},
        {VolumeDbRole, "volumeDb"},
        {LevelLeftRole, "levelLeft"},
        {LevelRightRole, "levelRight"},
        {MutedRole, "muted"},
        {MixesRole, "mixes"},
        {MasterRole, "isMaster"},
    };
}

void AudioModel::setChannels(const QList<AudioChannel> &channels)
{
    beginResetModel();
    m_strips.clear();
    m_strips.reserve(channels.size());
    for (const AudioChannel &channel : channels)
        m_strips.append(Strip{channel});
    endResetModel();
}

QList<AudioChannel> AudioModel::channels() const
{
    QList<AudioChannel> result;
    result.reserve(m_strips.size());
    for (const Strip &strip : m_strips)
        result.append(strip.channel);
    return result;
}

void AudioModel::setVolume(int row, double db)
{
    if (!validRow(row))
        return;

    // Arredonda para 0,1 dB: evita repintar a lista a cada pixel do fader.
    const double value = std::round(std::clamp(db, MinDb, MaxDb) * 10.0) / 10.0;
    if (m_strips[row].channel.volumeDb == value)
        return;

    m_strips[row].channel.volumeDb = value;
    notify(row, {VolumeDbRole});
    emit volumeChanged(row, value);
}

void AudioModel::toggleMute(int row)
{
    if (validRow(row))
        setMuted(row, !m_strips[row].channel.muted);
}

void AudioModel::setMuted(int row, bool muted)
{
    if (!validRow(row) || m_strips[row].channel.muted == muted)
        return;
    m_strips[row].channel.muted = muted;
    notify(row, {MutedRole});
    emit muteChanged(row, muted);
}

int AudioModel::masterRow() const
{
    for (int row = 0; row < m_strips.size(); ++row) {
        if (m_strips.at(row).channel.master)
            return row;
    }
    return -1;
}

AudioMixes::Mask AudioModel::mixes(int row) const
{
    return validRow(row) ? m_strips.at(row).channel.mixes : AudioMixes::Mask(0);
}

void AudioModel::setMixes(int row, AudioMixes::Mask mixes)
{
    const AudioMixes::Mask valid = mixes & AudioMixes::All;
    if (!validRow(row) || m_strips[row].channel.mixes == valid)
        return;
    m_strips[row].channel.mixes = valid;
    notify(row, {MixesRole});
    emit mixesChanged(row, valid);
}

void AudioModel::setLevels(int row, double leftDb, double rightDb)
{
    if (!validRow(row))
        return;

    Strip &strip = m_strips[row];
    strip.levelLeftDb = leftDb;
    strip.levelRightDb = rightDb;
    notify(row, {LevelLeftRole, LevelRightRole});
}

void AudioModel::notify(int row, const QList<int> &roles)
{
    const QModelIndex changed = index(row);
    emit dataChanged(changed, changed, roles);
}

} // namespace fourclip
