#include "ObsNdiSource.h"

#include "Logging.h"
#include "NdiSource.h"
#include "ObsNdiCapture.h"
#include "ObsSignalProbe.h"

#include <cstring>

namespace fourclip::ObsNdiSource {

namespace {

// Configuração da fonte (obs_data), lida pelo ObsNdiCapture ao criar.
constexpr const char *NameKey = "ndi_name";
constexpr const char *LowBandwidthKey = "ndi_low_bandwidth";
constexpr const char *ReceiveAudioKey = "ndi_receive_audio";
constexpr const char *TallyKey = "ndi_tally";

QByteArray utf8(const QString &text)
{
    return text.toUtf8();
}

NdiSource settingsFrom(obs_data_t *data)
{
    NdiSource settings;
    settings.ndiName = QString::fromUtf8(obs_data_get_string(data, NameKey));
    settings.bandwidth = obs_data_get_bool(data, LowBandwidthKey) ? NdiSource::Bandwidth::Low : NdiSource::Bandwidth::High;
    settings.receiveAudio = obs_data_get_bool(data, ReceiveAudioKey);
    settings.tally = obs_data_get_bool(data, TallyKey);
    return settings;
}

OBSDataAutoRelease dataFrom(const NdiSource &settings)
{
    OBSDataAutoRelease data = obs_data_create();
    obs_data_set_string(data, NameKey, utf8(settings.ndiName).constData());
    obs_data_set_bool(data, LowBandwidthKey, settings.bandwidth == NdiSource::Bandwidth::Low);
    obs_data_set_bool(data, ReceiveAudioKey, settings.receiveAudio);
    obs_data_set_bool(data, TallyKey, settings.tally);
    return data;
}

const char *displayName(void *)
{
    return "4clip · NDI";
}

void *createCapture(obs_data_t *data, obs_source_t *source)
{
    const auto *api = static_cast<const ndi::NdiApi *>(obs_source_get_type_data(source));
    if (!api)
        return nullptr;
    obs_source_set_async_unbuffered(source, true); // cada quadro na tela assim que chega
    return new ObsNdiCapture(source, *api, settingsFrom(data));
}

void destroyCapture(void *capture)
{
    delete static_cast<ObsNdiCapture *>(capture);
}

bool isRegistered()
{
    const char *type = nullptr;
    for (size_t index = 0; obs_enum_input_types(index, &type); ++index) {
        if (std::strcmp(type, Id) == 0)
            return true;
    }
    return false;
}

bool isNdi(obs_source_t *source)
{
    return source && std::strcmp(obs_source_get_id(source), Id) == 0;
}

} // namespace

void registerType(const ndi::NdiApi &api)
{
    if (isRegistered())
        return;
    obs_source_info info{};
    info.id = Id;
    info.type = OBS_SOURCE_TYPE_INPUT;
    info.output_flags = OBS_SOURCE_ASYNC_VIDEO | OBS_SOURCE_AUDIO | OBS_SOURCE_DO_NOT_DUPLICATE;
    info.get_name = displayName;
    info.create = createCapture;
    info.destroy = destroyCapture;
    info.type_data = const_cast<ndi::NdiApi *>(&api); // só lido (createCapture)
    obs_register_source(&info);
}

OBSSourceAutoRelease create(const Input &input)
{
    const NdiSource settings = NdiSource::fromSettings(input.settings);
    qCInfo(lcEngine).noquote() << "NDI" << input.name << "recebe" << settings.ndiName
                               << (settings.bandwidth == NdiSource::Bandwidth::Low ? "(banda baixa)" : "(banda alta)");
    OBSDataAutoRelease data = dataFrom(settings);
    OBSSourceAutoRelease source = obs_source_create_private(Id, utf8(input.name).constData(), data);
    if (!source) {
        qCWarning(lcEngine) << "Fonte NDI não criada:" << input.name;
        return source;
    }
    ObsSignalProbe::attach(source);
    return source;
}

void setTally(obs_source_t *source, const ndi::Tally &tally)
{
    if (!isNdi(source))
        return;
    if (auto *capture = static_cast<ObsNdiCapture *>(obs_obj_get_data(source)))
        capture->setTally(tally);
}

} // namespace fourclip::ObsNdiSource
