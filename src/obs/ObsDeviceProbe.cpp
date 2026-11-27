#include "ObsDeviceProbe.h"

#include "AudioChannel.h"
#include "AudioDeviceNames.h"
#include "Engine.h"
#include "Logging.h"
#include "ObsPlatformNames.h"

#include <QAudioDevice>
#include <QMediaDevices>

#include <algorithm>
#include <cmath>

namespace fourclip {

namespace {

// Canais de saída da escuta: depois dos canais do mixer (ObsAudioMixer usa de 10 a 10 + 16).
constexpr uint32_t FirstProbeChannel = 40;
constexpr float SilenceDb = -60.0f;
const char *const DeviceIdSetting = "device_id";

// Entradas e padrão do sistema pelo Qt Multimedia, achados pelo nome que a libobs mostra.
QAudioDevice qtDevice(const QString &name)
{
    const QList<QAudioDevice> inputs = QMediaDevices::audioInputs();
    const auto found = std::find_if(inputs.cbegin(), inputs.cend(),
                                    [&](const QAudioDevice &device) { return device.description() == name; });
    return found != inputs.cend() ? *found : QAudioDevice();
}

AudioInputDevice describe(const QString &id, const QString &name)
{
    const QAudioDevice device = qtDevice(name);
    AudioInputDevice info{id, name};
    info.inputs = device.isNull() ? 2 : std::max(1, device.maximumChannelCount());
    info.builtIn = AudioDeviceNames::looksBuiltIn(name);
    info.isDefault = !device.isNull() && device == QMediaDevices::defaultAudioInput();
    return info;
}

} // namespace

ObsDeviceProbe::~ObsDeviceProbe()
{
    stop();
}

void ObsDeviceProbe::start(const QStringList &devices)
{
    stop();
    uint32_t channel = FirstProbeChannel;
    for (const QString &device : devices.mid(0, Engine::MaxProbedDevices)) {
        if (std::unique_ptr<Probe> probe = create(device, channel++))
            m_probes.push_back(std::move(probe));
    }
}

void ObsDeviceProbe::stop()
{
    for (const std::unique_ptr<Probe> &probe : m_probes) {
        obs_volmeter_remove_callback(probe->meter, onMeter, probe.get());
        obs_volmeter_detach_source(probe->meter);
        obs_set_output_source(probe->outputChannel, nullptr);
    }
    m_probes.clear();
}

QList<AudioDeviceLevel> ObsDeviceProbe::poll()
{
    QList<AudioDeviceLevel> levels;
    for (const std::unique_ptr<Probe> &probe : m_probes)
        levels.append({probe->device, probe->peakDb.exchange(SilenceDb)});
    return levels;
}

std::unique_ptr<ObsDeviceProbe::Probe> ObsDeviceProbe::create(const QString &device, uint32_t outputChannel)
{
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_string(settings, DeviceIdSetting, device.toUtf8().constData());
    OBSSourceAutoRelease source = obs_source_create_private(ObsPlatformNames::AudioInput, "4clip · escuta", settings);
    if (!source) {
        qCWarning(lcEngine) << "Escuta sem fonte para o aparelho" << device;
        return nullptr;
    }
    auto probe = std::make_unique<Probe>();
    probe->device = device;
    probe->outputChannel = outputChannel;
    probe->source = std::move(source);
    // Nenhuma mixagem (fonte privada já nasce sem monitoramento): só o medidor.
    obs_source_set_audio_mixers(probe->source, 0);
    probe->meter = obs_volmeter_create(OBS_FADER_LOG);
    obs_volmeter_attach_source(probe->meter, probe->source);
    obs_volmeter_add_callback(probe->meter, onMeter, probe.get());
    obs_set_output_source(outputChannel, probe->source);
    return probe;
}

// Thread de áudio da libobs: guarda o maior pico até a próxima leitura.
void ObsDeviceProbe::onMeter(void *data, const float[], const float peak[], const float[])
{
    auto *probe = static_cast<Probe *>(data);
    const float loudest = std::max(std::isfinite(peak[0]) ? peak[0] : SilenceDb,
                                   std::isfinite(peak[1]) ? peak[1] : SilenceDb);
    float current = probe->peakDb.load();
    while (loudest > current && !probe->peakDb.compare_exchange_weak(current, loudest)) {
    }
}

QList<AudioInputDevice> ObsDeviceProbe::devices()
{
    QList<AudioInputDevice> devices;
    obs_properties_t *properties = obs_get_source_properties(ObsPlatformNames::AudioInput);
    obs_property_t *list = properties ? obs_properties_get(properties, DeviceIdSetting) : nullptr;
    const size_t count = list ? obs_property_list_item_count(list) : 0;
    for (size_t item = 0; item < count; ++item) {
        const QString id = QString::fromUtf8(obs_property_list_item_string(list, item));
        // A própria libobs lista a "Padrão": o 4clip mostra a dele.
        if (id.isEmpty() || id == DefaultAudioDevice)
            continue;
        devices.append(describe(id, QString::fromUtf8(obs_property_list_item_name(list, item))));
    }
    obs_properties_destroy(properties);
    return devices;
}

} // namespace fourclip
