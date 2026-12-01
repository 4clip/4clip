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
    case ChannelIdRole: return strip.channel.id;
    default: return sourceData(strip, role);
    }
}

QVariant AudioModel::sourceData(const Strip &strip, int role) const
{
    switch (role) {
    case DeviceRole: return strip.channel.device;
    case DeviceNameRole: return strip.source.deviceName;
    case DeviceInputsRole: return strip.source.deviceInputs;
    case DeviceBuiltInRole: return strip.source.builtIn;
    case SourceStateRole: return int(strip.source.state);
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
        {ChannelIdRole, "channelId"},
        {DeviceRole, "device"},
        {DeviceNameRole, "deviceName"},
        {DeviceInputsRole, "deviceInputs"},
        {DeviceBuiltInRole, "deviceBuiltIn"},
        {SourceStateRole, "sourceState"},
    };
}

void AudioModel::setChannels(const QList<AudioChannel> &list)
{
    QList<AudioChannel> channels = list;
    AudioChannels::assignMissingIds(channels); // quem abre o projeto já deu; testes e modelos não
    beginResetModel();
    m_strips.clear();
    m_strips.reserve(channels.size());
    for (const AudioChannel &channel : channels)
        m_strips.append(Strip{channel, {}});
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
    emit volumeChanged(idAt(row), value);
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
    emit muteChanged(idAt(row), muted);
}

int AudioModel::masterRow() const
{
    for (int row = 0; row < m_strips.size(); ++row) {
        if (m_strips.at(row).channel.master)
            return row;
    }
    return -1;
}

int AudioModel::rowOf(AudioChannelId id) const
{
    for (int row = 0; row < m_strips.size(); ++row) {
        if (m_strips.at(row).channel.id == id)
            return row;
    }
    return -1;
}

AudioChannelId AudioModel::idAt(int row) const
{
    return validRow(row) ? m_strips.at(row).channel.id : NoAudioChannel;
}

AudioChannel AudioModel::channel(int row) const
{
    return validRow(row) ? m_strips.at(row).channel : AudioChannel();
}

void AudioModel::insertChannel(int row, const AudioChannel &channel)
{
    const int first = masterRow() == 0 ? 1 : 0;
    const int at = std::clamp(row, first, int(m_strips.size()));
    beginInsertRows({}, at, at);
    m_strips.insert(at, Strip{channel, {}});
    endInsertRows();
}

void AudioModel::removeChannel(AudioChannelId id)
{
    const int row = rowOf(id);
    if (!validRow(row))
        return;
    beginRemoveRows({}, row, row);
    m_strips.removeAt(row);
    endRemoveRows();
}

void AudioModel::setName(AudioChannelId id, const QString &name)
{
    const int row = rowOf(id);
    if (!validRow(row) || m_strips.at(row).channel.name == name)
        return;
    m_strips[row].channel.name = name;
    notify(row, {NameRole});
}

void AudioModel::setDevice(AudioChannelId id, const QString &device)
{
    const int row = rowOf(id);
    if (!validRow(row) || m_strips.at(row).channel.device == device)
        return;
    m_strips[row].channel.device = device;
    notify(row, {DeviceRole});
}

void AudioModel::setSource(AudioChannelId id, const Source &source)
{
    const int row = rowOf(id);
    if (!validRow(row) || m_strips.at(row).source == source)
        return;
    m_strips[row].source = source;
    notify(row, {DeviceNameRole, DeviceInputsRole, DeviceBuiltInRole, SourceStateRole});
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
    emit mixesChanged(idAt(row), valid);
}

void AudioModel::setLevels(AudioChannelId channel, double leftDb, double rightDb)
{
    const int row = rowOf(channel);
    if (!validRow(row))
        return;

    const auto roundMeterDb = [](double db) {
        return (!std::isfinite(db) || db <= MinDb) ? MinDb : std::round(db * 2.0) / 2.0;
    };
    leftDb = roundMeterDb(leftDb);
    rightDb = roundMeterDb(rightDb);

    Strip &strip = m_strips[row];
    // Silêncio e oscilações menores que 0,5 dB chegam a cada lote: sem mudança visível, não reavalia.
    if (strip.levelLeftDb == leftDb && strip.levelRightDb == rightDb)
        return;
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
