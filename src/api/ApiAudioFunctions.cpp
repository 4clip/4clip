#include "ApiAudioFunctions.h"

#include "AudioModel.h"
#include "AudioRouting.h"
#include "AudioSettingsController.h"

namespace fourclip {

namespace {

const QString InputKey = QStringLiteral("input");
const QString ValueKey = QStringLiteral("value");

} // namespace

ApiAudioFunctions::ApiAudioFunctions(ApiAudioTargets targets)
    : m_targets(targets)
{
    Q_ASSERT(targets.available());
}

void ApiAudioFunctions::addTo(const Register &add)
{
    addChannelFunctions(add);
    addMasterFunctions(add);
    addBusFunctions(add);
}

// SetVolume, Audio/AudioOn/AudioOff (mudo) e AudioBus/AudioBusOn/AudioBusOff (envio aos buses).
void ApiAudioFunctions::addChannelFunctions(const Register &add)
{
    add(QStringLiteral("SetVolume"), [this](const ApiParams &p) {
        return withChannel(p, [this, &p](int row) { return setVolume(row, p); });
    });
    for (const auto &[suffix, change] : variants()) {
        add(QStringLiteral("Audio") + suffix, [this, change](const ApiParams &p) {
            return withChannel(p, [this, change](int row) { return setAudible(row, change); });
        });
        add(QStringLiteral("AudioBus") + suffix, [this, change](const ApiParams &p) {
            return withChannel(p, [this, &p, change](int row) { return route(row, p, change); });
        });
    }
}

// SetMasterVolume e MasterAudio/MasterAudioOn/MasterAudioOff: a faixa do Master.
void ApiAudioFunctions::addMasterFunctions(const Register &add)
{
    add(QStringLiteral("SetMasterVolume"), [this](const ApiParams &p) {
        const int row = masterRow();
        return row < 0 ? ApiResult::failure(tr("Este preset não tem Master no mixer.")) : setVolume(row, p);
    });
    for (const auto &[suffix, change] : variants()) {
        add(QStringLiteral("MasterAudio") + suffix, [this, change](const ApiParams &) {
            const int row = masterRow();
            return row < 0 ? ApiResult::failure(tr("Este preset não tem Master no mixer.")) : setAudible(row, change);
        });
    }
}

// BusAAudio, BusAAudioOn, BusAAudioOff... até E: liga e desliga o bus (Configurações › Áudio).
void ApiAudioFunctions::addBusFunctions(const Register &add)
{
    for (int mix = AudioMixes::FirstBus; mix < AudioMixes::Count; ++mix) {
        const QString name = QStringLiteral("Bus%1Audio").arg(AudioMixes::letter(mix));
        add(name, [this, mix](const ApiParams &) { return setBusActive(mix, Change::Toggle); });
        add(name + QStringLiteral("On"), [this, mix](const ApiParams &) { return setBusActive(mix, Change::On); });
        add(name + QStringLiteral("Off"), [this, mix](const ApiParams &) { return setBusActive(mix, Change::Off); });
    }
}

// Nome do canal (sem diferenciar maiúsculas) ou número da faixa, da esquerda, começando em 1.
ApiAudioFunctions::ChannelParam ApiAudioFunctions::channelParam(const ApiParams &params) const
{
    const QString value = params.value(InputKey).trimmed();
    if (value.isEmpty())
        return {-1, tr("Esta função precisa do parâmetro input (nome ou número do canal no mixer).")};
    const QList<AudioChannel> channels = m_targets.channels->channels();
    bool isNumber = false;
    const int number = value.toInt(&isNumber);
    if (isNumber && number >= 1 && number <= channels.size())
        return {number - 1, {}};
    for (int row = 0; row < channels.size(); ++row) {
        if (channels.at(row).name.compare(value, Qt::CaseInsensitive) == 0)
            return {row, {}};
    }
    return {-1, tr("Canal de áudio não encontrado: %1").arg(value)};
}

ApiResult ApiAudioFunctions::withChannel(const ApiParams &params, const std::function<ApiResult(int)> &action) const
{
    const ChannelParam channel = channelParam(params);
    return channel.row < 0 ? ApiResult::failure(channel.error) : action(channel.row);
}

// Value de 0 a 100 (100 = 0 dB, o nível original), como no vMix.
ApiResult ApiAudioFunctions::setVolume(int row, const ApiParams &params) const
{
    bool ok = false;
    const double percent = params.value(ValueKey).trimmed().replace(QLatin1Char(','), QLatin1Char('.')).toDouble(&ok);
    if (!ok || percent < 0.0 || percent > AudioVolume::MaxPercent)
        return ApiResult::failure(tr("O parâmetro value precisa ser um número de 0 a 100."));
    m_targets.channels->setVolume(row, AudioVolume::dbFromPercent(percent));
    return ApiResult::success();
}

// "Audio" do vMix: liga e desliga o som (On = com som, Off = mudo).
ApiResult ApiAudioFunctions::setAudible(int row, Change change) const
{
    const bool audible = !m_targets.channels->channels().at(row).muted;
    m_targets.channels->setMuted(row, !applied(audible, change));
    return ApiResult::success();
}

ApiResult ApiAudioFunctions::route(int row, const ApiParams &params, Change change) const
{
    const int mix = AudioMixes::fromLetter(params.value(ValueKey));
    if (!AudioMixes::isValid(mix))
        return ApiResult::failure(tr("O parâmetro value precisa ser M (Master) ou um bus de A a E."));
    const bool routed = m_targets.channels->mixes(row) & AudioMixes::bit(mix);
    // Sempre pelo AudioRouting, mesmo sem mudança: ele recusa o Master e bus desligado.
    const bool wanted = applied(routed, change);
    const QString refusal = m_targets.routing->setRouted(row, mix, wanted);
    return refusal.isEmpty() ? ApiResult::success() : ApiResult::failure(refusal);
}

ApiResult ApiAudioFunctions::setBusActive(int mix, Change change) const
{
    const bool active = m_targets.settings->settings().bus(mix).active;
    const QString refusal = m_targets.settings->setBusActive(mix, applied(active, change));
    return refusal.isEmpty() ? ApiResult::success() : ApiResult::failure(refusal);
}

// Sem sufixo alterna; "On" e "Off" fixam (AudioOn, AudioBusOff, MasterAudioOn...).
const QList<std::pair<QString, ApiAudioFunctions::Change>> &ApiAudioFunctions::variants()
{
    static const QList<std::pair<QString, Change>> list{
        {QString(), Change::Toggle}, {QStringLiteral("On"), Change::On}, {QStringLiteral("Off"), Change::Off}};
    return list;
}

bool ApiAudioFunctions::applied(bool current, Change change)
{
    switch (change) {
    case Change::On: return true;
    case Change::Off: return false;
    case Change::Toggle: break;
    }
    return !current;
}

int ApiAudioFunctions::masterRow() const
{
    return m_targets.channels->masterRow();
}

} // namespace fourclip
