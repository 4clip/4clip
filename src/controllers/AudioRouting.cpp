#include "AudioRouting.h"

#include "AudioModel.h"
#include "AudioSettingsController.h"
#include "Engine.h"
#include "Logging.h"

namespace fourclip {

AudioRouting::AudioRouting(Engine *engine, AudioModel *channels, AudioSettingsController *settings, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_channels(channels)
    , m_settings(settings)
{
    Q_ASSERT(engine && channels && settings);
    connect(channels, &AudioModel::mixesChanged, this, [this](AudioChannelId channel) {
        send(m_channels->rowOf(channel));
        updateUsage();
    });
    // Projeto aberto: o motor recebe tudo em loadProject e depois em reset().
    connect(channels, &QAbstractItemModel::modelReset, this, [this] {
        m_sent.clear();
        updateUsage();
    });
    // Canal novo ou que voltou pelo Desfazer: o motor já o criou; aqui vai o que vale dele.
    connect(channels, &QAbstractItemModel::rowsInserted, this, [this](const QModelIndex &, int first, int last) {
        for (int row = first; row <= last; ++row)
            send(row);
        updateUsage();
    });
    connect(channels, &QAbstractItemModel::rowsRemoved, this, [this] {
        forgetRemoved();
        updateUsage();
    });
    connect(settings, &AudioSettingsController::changed, this, [this] {
        sendAll();
        updateUsage();
    });
    updateUsage();
}

void AudioRouting::reset()
{
    m_sent.clear();
    sendAll();
    updateUsage();
}

QString AudioRouting::setRouted(int row, int mix, bool on)
{
    if (!m_channels->validRow(row) || !AudioMixes::isValid(mix))
        return tr("Canal ou bus inválido.");
    if (row == m_channels->masterRow())
        return tr("O Master não tem roteamento: ele já é a soma dos canais.");
    if (on && !m_settings->settings().mixAvailable(mix))
        return tr("O bus %1 está desligado. Ative-o em Configurações › Áudio.").arg(AudioMixes::letter(mix));
    const AudioMixes::Mask current = m_channels->mixes(row);
    const AudioMixes::Mask bit = AudioMixes::bit(mix);
    m_channels->setMixes(row, on ? current | bit : current & AudioMixes::Mask(~bit));
    return {};
}

void AudioRouting::toggle(int row, const QString &letter)
{
    const int mix = AudioMixes::fromLetter(letter);
    if (!m_channels->validRow(row) || !AudioMixes::isValid(mix))
        return;
    const bool routed = m_channels->mixes(row) & AudioMixes::bit(mix);
    const QString refusal = setRouted(row, mix, !routed);
    if (!refusal.isEmpty())
        qCDebug(lcApp) << "Roteamento recusado:" << refusal;
}

void AudioRouting::masterOnlyForAll()
{
    for (int row = 0; row < m_channels->rowCount(); ++row) {
        if (row != m_channels->masterRow())
            m_channels->setMixes(row, AudioMixes::MasterOnly);
    }
}

AudioMixes::Mask AudioRouting::effective(int row) const
{
    return m_channels->mixes(row) & m_settings->settings().availableMixes();
}

void AudioRouting::sendAll()
{
    for (int row = 0; row < m_channels->rowCount(); ++row)
        send(row);
}

void AudioRouting::send(int row)
{
    if (!m_channels->validRow(row) || row == m_channels->masterRow())
        return;
    const AudioChannelId channel = m_channels->idAt(row);
    const int mixes = effective(row);
    if (m_sent.contains(channel) && m_sent.value(channel) == mixes)
        return;
    m_sent.insert(channel, mixes);
    if (m_engine)
        m_engine->setAudioMixes(channel, AudioMixes::Mask(mixes));
    qCDebug(lcApp) << "Roteamento do canal" << channel << AudioMixes::letters(AudioMixes::Mask(mixes));
}

void AudioRouting::forgetRemoved()
{
    m_sent.removeIf([this](const auto &sent) { return m_channels->rowOf(sent.key()) < 0; });
}

void AudioRouting::updateUsage()
{
    const AudioSettings &settings = m_settings->settings();
    QVariantList usage;
    for (int mix = AudioMixes::FirstBus; mix < AudioMixes::Count; ++mix) {
        const bool headphones = !settings.headphonesDevice.isEmpty() && settings.headphonesMix == mix;
        usage.append(QVariantMap{{QStringLiteral("letter"), AudioMixes::letter(mix)},
                                 {QStringLiteral("channels"), routedChannels(mix)},
                                 {QStringLiteral("headphones"), headphones}});
    }
    if (usage == m_usage)
        return;
    m_usage = usage;
    emit usageChanged();
}

int AudioRouting::routedChannels(int mix) const
{
    int count = 0;
    for (int row = 0; row < m_channels->rowCount(); ++row) {
        if (row != m_channels->masterRow() && (m_channels->mixes(row) & AudioMixes::bit(mix)))
            ++count;
    }
    return count;
}

} // namespace fourclip
