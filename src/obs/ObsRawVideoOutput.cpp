#include "ObsRawVideoOutput.h"

#include "Logging.h"

#include <QCoreApplication>

#include <cstdint>
#include <cstring>

namespace fourclip {

namespace {

constexpr const char *TypeId = "fourclip_raw_video";
constexpr const char *OwnerKey = "owner"; // a saída do 4clip dona desta, nas configurações
constexpr uint32_t NoFlags = 0;

// O que a libobs guarda como `data` da saída.
struct Sink
{
    obs_output_t *output = nullptr;
    void *owner = nullptr;
};

} // namespace

std::unique_ptr<ObsRawVideoOutput> ObsRawVideoOutput::start(video_t *video, const video_scale_info *conversion,
                                                            Receiver receiver, void *param, QString *error)
{
    registerType();
    std::unique_ptr<ObsRawVideoOutput> raw(new ObsRawVideoOutput(receiver, param));
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_int(settings, OwnerKey, static_cast<long long>(reinterpret_cast<std::intptr_t>(raw.get())));
    raw->m_output = obs_output_create(TypeId, "4clip · vídeo cru", settings, nullptr);
    if (raw->m_output && video) {
        obs_output_set_media(raw->m_output, video, obs_get_audio());
        if (conversion)
            obs_output_set_video_conversion(raw->m_output, conversion);
        if (obs_output_start(raw->m_output))
            return raw;
    }
    qCWarning(lcEngine) << "NDI: a libobs recusou a saída raw (obs_output_start ou view sem vídeo)";
    *error = QCoreApplication::translate("ObsEngine", "o vídeo não chegou ao NDI; desligue e ligue a saída de novo");
    return nullptr;
}

ObsRawVideoOutput::ObsRawVideoOutput(Receiver receiver, void *param)
    : m_receiver(receiver)
    , m_param(param)
{
}

ObsRawVideoOutput::~ObsRawVideoOutput()
{
    m_output = nullptr; // obs_output_destroy: para, espera a captura acabar e chama `destroy`
}

// A libobs esquece os tipos registrados no obs_shutdown (os testes iniciam mais de uma vez):
// confere na lista em vez de guardar um "já registrei".
bool ObsRawVideoOutput::isRegistered()
{
    const char *type = nullptr;
    for (size_t index = 0; obs_enum_output_types(index, &type); ++index) {
        if (std::strcmp(type, TypeId) == 0)
            return true;
    }
    return false;
}

void ObsRawVideoOutput::registerType()
{
    if (isRegistered())
        return;
    obs_output_info info{};
    info.id = TypeId;
    info.flags = OBS_OUTPUT_VIDEO;
    info.get_name = [](void *) { return "4clip · vídeo cru"; };
    info.create = &ObsRawVideoOutput::create;
    info.destroy = [](void *data) { delete static_cast<Sink *>(data); };
    info.start = &ObsRawVideoOutput::begin;
    info.stop = &ObsRawVideoOutput::end;
    info.raw_video = &ObsRawVideoOutput::deliver;
    obs_register_output(&info);
}

void *ObsRawVideoOutput::create(obs_data_t *settings, obs_output_t *output)
{
    auto *sink = new Sink;
    sink->output = output;
    sink->owner = reinterpret_cast<void *>(static_cast<std::intptr_t>(obs_data_get_int(settings, OwnerKey)));
    return sink;
}

bool ObsRawVideoOutput::begin(void *data)
{
    obs_output_t *output = static_cast<Sink *>(data)->output;
    return obs_output_can_begin_data_capture(output, NoFlags) && obs_output_begin_data_capture(output, NoFlags);
}

void ObsRawVideoOutput::end(void *data, uint64_t)
{
    obs_output_end_data_capture(static_cast<Sink *>(data)->output);
}

// Thread de vídeo da libobs.
void ObsRawVideoOutput::deliver(void *data, video_data *frame)
{
    const auto *owner = static_cast<const ObsRawVideoOutput *>(static_cast<Sink *>(data)->owner);
    if (owner)
        owner->m_receiver(owner->m_param, frame);
}

} // namespace fourclip
