#include "AudioChannelsController.h"

#include "AudioChannelNames.h"
#include "AudioInputWatch.h"
#include "AudioModel.h"
#include "Engine.h"
#include "Logging.h"

#include <algorithm>

namespace fourclip {

AudioChannelsController::AudioChannelsController(Engine *engine, AudioModel *channels, AudioInputWatch *inputs,
                                                 QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_channels(channels)
    , m_inputs(inputs)
{
    Q_ASSERT(engine && channels && inputs);
    connect(channels, &QAbstractItemModel::modelReset, this, [this] {
        // Preset novo: o Desfazer era do anterior.
        m_nextId = AudioChannels::nextId(m_channels->channels());
        dismissUndo();
        emit countChanged();
    });
    connect(channels, &QAbstractItemModel::rowsInserted, this, &AudioChannelsController::countChanged);
    connect(channels, &QAbstractItemModel::rowsRemoved, this, &AudioChannelsController::countChanged);
    m_nextId = AudioChannels::nextId(channels->channels());
}

bool AudioChannelsController::canAdd() const
{
    return AudioChannels::sourceCount(m_channels->channels()) < MaxAudioChannels;
}

int AudioChannelsController::maxNameLength() const
{
    return AudioChannelNames::MaxLength;
}

int AudioChannelsController::add(const QString &device, const QString &name, int mixes)
{
    if (!canAdd() || device.isEmpty())
        return -1;
    AudioChannel channel;
    channel.id = takeId();
    channel.device = device;
    channel.name = AudioChannelNames::cleaned(name);
    if (channel.name.isEmpty())
        channel.name = suggestedName(device);
    channel.mixes = AudioMixes::Mask(mixes) & AudioMixes::All;
    // No ar, um canal novo com volume cheio pode estourar a transmissão.
    channel.muted = m_onAir;
    m_engine->addAudioChannel(channel);
    m_channels->insertChannel(m_channels->rowCount(), channel);
    qCInfo(lcApp) << "Canal de áudio adicionado:" << channel.name << channel.device << "mudo:" << channel.muted;
    if (channel.muted)
        emit noticeRaised(tr("Canal \"%1\" adicionado. Está mudo: clique em M para liberar.").arg(channel.name));
    return m_channels->rowOf(channel.id);
}

void AudioChannelsController::rename(int row, const QString &name)
{
    const QString cleaned = AudioChannelNames::cleaned(name);
    if (!isEditable(row) || cleaned.isEmpty())
        return;
    // O nome é só da tela: a fonte no motor continua (renomear não corta o som).
    m_channels->setName(m_channels->idAt(row), cleaned);
}

void AudioChannelsController::setDevice(int row, const QString &device)
{
    if (!isEditable(row) || device.isEmpty() || m_channels->channel(row).device == device)
        return;
    const AudioChannelId id = m_channels->idAt(row);
    m_channels->setDevice(id, device);
    // Volume, mudo e envio ficam; só a fonte é refeita no aparelho novo.
    m_engine->updateAudioChannel(m_channels->channel(row));
    m_inputs->check();
    qCInfo(lcApp) << "Canal de áudio" << id << "trocou de aparelho:" << device;
}

void AudioChannelsController::remove(int row)
{
    if (!isEditable(row))
        return;
    const AudioChannel channel = m_channels->channel(row);
    m_removed = Removed{channel, row};
    m_engine->removeAudioChannel(channel.id);
    m_channels->removeChannel(channel.id);
    qCInfo(lcApp) << "Canal de áudio removido:" << channel.name;
    emit undoChanged();
}

void AudioChannelsController::undoRemove()
{
    if (!m_removed || !canAdd())
        return;
    const Removed removed = *m_removed;
    m_removed.reset();
    restore(removed);
    emit undoChanged();
}

void AudioChannelsController::dismissUndo()
{
    if (!m_removed)
        return;
    m_removed.reset();
    emit undoChanged();
}

bool AudioChannelsController::isAudibleOnAir(int row) const
{
    if (!m_onAir || !isEditable(row))
        return false;
    const AudioChannel channel = m_channels->channel(row);
    const QModelIndex index = m_channels->index(row);
    const double level = std::max(m_channels->data(index, AudioModel::LevelLeftRole).toDouble(),
                                  m_channels->data(index, AudioModel::LevelRightRole).toDouble());
    const bool toMaster = channel.mixes & AudioMixes::bit(AudioMixes::Master);
    return !channel.muted && toMaster && level > SilentDb;
}

QString AudioChannelsController::suggestedName(const QString &device) const
{
    const AudioInputDevice *found = m_inputs->find(device);
    const AudioChannelNames::Device info{found && found->builtIn, found ? found->inputs : 2};
    return AudioChannelNames::suggested(info, m_channels->channels());
}

QString AudioChannelsController::duplicateName(const QString &name, int exceptRow) const
{
    return AudioChannelNames::duplicateOf(name, m_channels->channels(), m_channels->idAt(exceptRow));
}

void AudioChannelsController::setOnAir(bool onAir)
{
    if (m_onAir == onAir)
        return;
    m_onAir = onAir;
    emit onAirChanged();
}

bool AudioChannelsController::isEditable(int row) const
{
    return m_channels->validRow(row) && row != m_channels->masterRow();
}

AudioChannelId AudioChannelsController::takeId()
{
    m_nextId = std::max(m_nextId, AudioChannels::nextId(m_channels->channels()));
    return m_nextId++;
}

void AudioChannelsController::restore(const Removed &removed)
{
    m_engine->addAudioChannel(removed.channel);
    m_channels->insertChannel(removed.row, removed.channel);
    qCInfo(lcApp) << "Canal de áudio de volta:" << removed.channel.name;
}

} // namespace fourclip
