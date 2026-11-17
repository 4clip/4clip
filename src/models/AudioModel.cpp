#include "AudioModel.h"

#include <algorithm>
#include <cmath>

namespace take {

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
    case BusARole: return strip.channel.busA;
    case BusBRole: return strip.channel.busB;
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
        {BusARole, "busA"},
        {BusBRole, "busB"},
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
    if (!validRow(row))
        return;

    bool &muted = m_strips[row].channel.muted;
    muted = !muted;
    notify(row, {MutedRole});
    emit muteChanged(row, muted);
}

void AudioModel::toggleBus(int row, const QString &bus)
{
    if (!validRow(row))
        return;

    AudioChannel &channel = m_strips[row].channel;
    if (bus == QLatin1String("A")) {
        channel.busA = !channel.busA;
        notify(row, {BusARole});
    } else if (bus == QLatin1String("B")) {
        channel.busB = !channel.busB;
        notify(row, {BusBRole});
    }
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

} // namespace take
