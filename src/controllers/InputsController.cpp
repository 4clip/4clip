#include "InputsController.h"

#include "BrowserSource.h"
#include "CameraCatalog.h"
#include "CameraResolution.h"
#include "FrameFit.h"
#include "InputCatalog.h"
#include "InputDraft.h"
#include "InputModel.h"
#include "InputReferences.h"
#include "InputSecrets.h"
#include "ListenerPortProbe.h"
#include "LayerRules.h"
#include "Logging.h"
#include "MediaItem.h"
#include "InputAvailability.h"
#include "StreamSource.h"
#include "StreamUrl.h"
#include "OverlayController.h"
#include "Placement.h"

#include <QHash>
#include "SwitcherController.h"
#include "VideoLoop.h"

namespace fourclip {

InputsController::InputsController(Engine *engine, InputModel *inputs, SwitcherController *switcher,
                                   OverlayController *overlays, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_inputs(inputs)
    , m_switcher(switcher)
    , m_overlays(overlays)
    , m_cameras(new CameraCatalog(engine, this))
{
    Q_ASSERT(engine && inputs && switcher && overlays);
}

void InputsController::retranslate()
{
    emit kindsChanged();
    emit placementPresetsChanged();
    m_cameras->retranslate();
}

QVariantList InputsController::kinds() const
{
    QVariantList result;
    for (const InputKindInfo &info : InputCatalog::all()) {
        const QString reason = InputAvailability::problem(info.kind, m_engine);
        result.append(QVariantMap{
            {QStringLiteral("kind"), int(info.kind)},
            {QStringLiteral("name"), InputKind::displayName(info.kind)},
            {QStringLiteral("category"), info.category},
            {QStringLiteral("available"), reason.isEmpty()},
            {QStringLiteral("reason"), reason},
        });
    }
    return result;
}

QVariantList InputsController::placementPresets() const
{
    QVariantList result;
    for (const PlacementPreset &preset : PlacementPresets::all()) {
        result.append(QVariantMap{
            {QStringLiteral("key"), preset.key},
            {QStringLiteral("name"), presetName(preset.key)},
            {QStringLiteral("placement"), preset.placement.toMap()},
        });
    }
    return result;
}

QString InputsController::presetName(const QString &key)
{
    static const QHash<QString, const char *> names{
        {QStringLiteral("fullscreen"), QT_TR_NOOP("Tela cheia")},
        {QStringLiteral("pipTopRight"), QT_TR_NOOP("PiP canto direito alto")},
        {QStringLiteral("pipTopLeft"), QT_TR_NOOP("PiP canto esquerdo alto")},
        {QStringLiteral("pipBottomRight"), QT_TR_NOOP("PiP canto direito baixo")},
        {QStringLiteral("pipBottomLeft"), QT_TR_NOOP("PiP canto esquerdo baixo")},
        {QStringLiteral("halfLeft"), QT_TR_NOOP("Metade esquerda")},
        {QStringLiteral("halfRight"), QT_TR_NOOP("Metade direita")},
    };
    const char *name = names.value(key);
    return name ? tr(name) : key;
}

int InputsController::add(const QVariantMap &draft)
{
    Input input = InputDraft::toInput(draft, m_inputs->nextId());
    if (!accept(input, draft))
        return NoInput;
    NewInputAudio::applyMediaDefaults(input, m_engine->supportsAlwaysOnInputAudio());

    m_inputs->append(input);
    m_engine->addInput(input);
    qCInfo(lcSwitcher) << "Input adicionado:" << input.id << input.name;
    emit inputAdded(input.id);
    // "Mandar direto para o preview" do diálogo; ausente (TourRehearsal, cópias): fica na grade.
    if (draft.value(QStringLiteral("toPreview"), false).toBool())
        m_switcher->selectPreview(input.id);
    return input.id;
}

// O painel guarda o rascunho de quando abriu: o mudo (♪ do cartão) não vem dele, e a repetição
// do Vídeo só vem dele se o operador mexeu nela no painel (o ↻ da barra pode ter mudado depois).
bool InputsController::update(int inputId, const QVariantMap &draft)
{
    const Input *current = m_inputs->find(inputId);
    if (!current)
        return false;

    Input input = InputDraft::toInput(draft, inputId);
    input.kind = current->kind; // o tipo não muda depois de criado
    // Input de plugin: as configurações são do plugin (PluginHost::setInputState); o painel
    // de propriedades só muda nome, abas e as abas comuns.
    if (input.kind == InputKind::Plugin)
        input.settings = current->settings;
    input.muted = current->muted; // só o ♪ do cartão muda o mudo (toggleMute), nunca o rascunho
    input.minimized = current->minimized; // idem o botão direito (toggleMinimized)
    VideoLoop::keepCurrent(input, *current, draft);
    keepSecret(input, *current, draft);
    if (!accept(input, draft))
        return false;

    const Input before = *current;
    m_inputs->replace(input);
    // Nome, abas da grade, abas das propriedades e a repetição do Vídeo não recriam a fonte
    // (uma câmera no ar não pisca); só a configuração da fonte e o texto recriam.
    if (affectsSource(before, input))
        m_engine->updateInput(input);
    else
        applyInPlace(before, input);
    return true;
}

int InputsController::duplicate(int inputId)
{
    const Input *original = m_inputs->find(inputId);
    if (!original)
        return NoInput;

    QVariantMap draft = InputDraft::fromInput(*original);
    draft.insert(QStringLiteral("name"), tr("%1 (cópia)").arg(original->name));
    // A cópia ganha a própria chave no cofre, com a mesma senha.
    QVariantMap settings = draft.value(QStringLiteral("settings")).toMap();
    settings.remove(QStringLiteral("secretId"));
    // Dois inputs não abrem a mesma porta: a cópia de um listener escuta na próxima livre, com o
    // mesmo endereço (interface, streamid...).
    const StreamSource stream = StreamSource::fromSettings(settings);
    if (const int port = StreamUrl::listenerPort(stream); original->kind == InputKind::Stream && port > 0)
        settings.insert(QStringLiteral("url"),
                        StreamUrl::withPort(stream.url, firstFreePort(port, m_inputs->inputs())));
    draft.insert(QStringLiteral("settings"), settings);
    draft.insert(QStringLiteral("passphrase"), original->secret);
    return add(draft);
}

void InputsController::remove(int inputId)
{
    if (!m_inputs->contains(inputId))
        return;
    // Primeiro sai do ar, depois some do motor e da grade.
    m_switcher->forgetInput(inputId);
    m_overlays->forgetInput(inputId);
    forgetReferencesTo(inputId);
    m_engine->removeInput(inputId);
    m_inputs->remove(inputId);
    qCInfo(lcSwitcher) << "Input removido:" << inputId;
}

bool InputsController::reorder(int inputId, int position)
{
    return m_inputs->move(inputId, position);
}

void InputsController::next(int inputId)
{
    if (m_inputs->contains(inputId))
        m_engine->stepSequence(inputId, +1);
}

void InputsController::previous(int inputId)
{
    if (m_inputs->contains(inputId))
        m_engine->stepSequence(inputId, -1);
}

void InputsController::reconnect(int inputId)
{
    const Input *input = m_inputs->find(inputId);
    if (!input || !InputKind::receivesFromNetwork(input->kind))
        return;
    qCInfo(lcSwitcher) << "Reconectando o input" << inputId;
    m_engine->updateInput(*input);
}

void InputsController::toggleMute(int inputId)
{
    if (!m_inputs->contains(inputId))
        return;
    m_inputs->toggleMute(inputId);
    m_engine->setInputMuted(inputId, m_inputs->find(inputId)->muted);
}

void InputsController::toggleMinimized(int inputId)
{
    if (const Input *input = m_inputs->find(inputId))
        m_inputs->setMinimized(inputId, !input->minimized);
}

QVariantMap InputsController::draftFor(int inputId) const
{
    const Input *input = m_inputs->find(inputId);
    if (!input)
        return {};
    QVariantMap draft = InputDraft::fromInput(*input);
    VideoLoop::markOpened(draft, *input);
    return draft;
}

QVariantMap InputsController::newDraft(int kind) const
{
    const auto value = static_cast<InputKind::Value>(kind);
    Input input;
    input.kind = value;
    input.name = InputDraft::defaultName(value, m_inputs->countOfKind(value) + 1);
    if (value == InputKind::Stream) { // começa como no mockup: SRT esperando na primeira porta livre
        StreamSource stream = StreamSource::listenerDefault();
        stream.url = StreamUrl::listenerUrl(freeListenerPort(NoInput));
        input.settings = stream.toSettings();
    }
    if (value == InputKind::Browser) // 1920×1080, 30 fps, fundo transparente (AddBrowser)
        input.settings = BrowserSource().toSettings();
    if (value == InputKind::Title) // começa como lower third, o modelo marcado no mockup AddTitle
        input.slide.layout = SlideLayout::LowerThird;
    input.audio.mode = InputAudio::defaultModeFor(value); // vídeo e lista tocam pelo ▶ fora do ar
    // Sem a fonte dos padrões (testes, ferramentas): o input nasce com som, como antes.
    (m_newInputAudio ? m_newInputAudio() : NewInputAudio{.followVideo = true, .muteCameras = false}).applyTo(input);
    return InputDraft::fromInput(input);
}

int InputsController::freeListenerPort(int inputId) const
{
    QList<Input> others = m_inputs->inputs();
    others.removeIf([inputId](const Input &input) { return input.id == inputId; });
    return firstFreePort(StreamSource::DefaultListenerPort, others);
}

// Pula também a porta que outro programa já ocupa: o input nasceria "porta em uso".
int InputsController::firstFreePort(int from, const QList<Input> &inputs)
{
    return StreamUrl::freeListenerPort(from, inputs, &ListenerPortProbe::inUse);
}

QString InputsController::check(const QVariantMap &draft, int inputId) const
{
    return problemWith(InputDraft::toInput(draft, inputId));
}

QString InputsController::mediaType(const QString &file) const
{
    MediaItem::Type type;
    if (!MediaItem::typeOf(file, &type))
        return {};
    switch (type) {
    case MediaItem::Type::Image: return QStringLiteral("image");
    case MediaItem::Type::Video: return QStringLiteral("video");
    case MediaItem::Type::Audio: return QStringLiteral("audio");
    }
    return {};
}

QVariantList InputsController::devices(int kind) const
{
    if (static_cast<InputKind::Value>(kind) == InputKind::Camera)
        return m_cameras->devices();
    QVariantList result;
    if (!m_engine)
        return result;
    for (const DeviceInfo &device : m_engine->devices(static_cast<InputKind::Value>(kind)))
        result.append(QVariantMap{{QStringLiteral("id"), device.id}, {QStringLiteral("name"), device.name}});
    return result;
}

QString InputsController::freeCamera() const
{
    QStringList used;
    for (const Input &input : m_inputs->inputs()) {
        if (input.kind == InputKind::Camera)
            used.append(input.settings.value(QStringLiteral("device")).toString());
    }
    return m_cameras->firstFree(used);
}

bool InputsController::hasAudio(int kind) const
{
    return InputKind::hasAudio(static_cast<InputKind::Value>(kind));
}

bool InputsController::frameFitSupported(int kind) const
{
    return FrameFits::appliesTo(static_cast<InputKind::Value>(kind));
}

QString InputsController::frameFitOf(const QVariantMap &settings) const
{
    return FrameFits::idOf(FrameFits::fromId(settings.value(FrameFits::key()).toString()));
}

QStringList InputsController::supportedResolutions(const QString &device) const
{
    return m_engine && !device.isEmpty() ? m_engine->cameraResolutions(device) : QStringList();
}

QString InputsController::effectiveResolution(const QString &device, const QString &wanted) const
{
    return CameraResolution::effective(wanted, supportedResolutions(device));
}

QVariantList InputsController::cameraResolutions(const QString &device) const
{
    const QStringList supported = supportedResolutions(device);
    QVariantList result;
    for (const QString &id : QStringList{CameraResolution::automatic()} + CameraResolution::known()) {
        if (CameraResolution::effective(id, supported) != id)
            continue;
        const QSize size = CameraResolution::size(id);
        result.append(QVariantMap{{QStringLiteral("id"), id},
                                  {QStringLiteral("width"), size.width()},
                                  {QStringLiteral("height"), size.height()}});
    }
    return result;
}

// "Permitir interação" do Navegador não recria a página (BrowserSource::engineSettings), nem a
// repetição do Vídeo (VideoLoop::sourceSettings), nem o áudio do Stream (connectionSettings),
// nem o enquadramento (FrameFits::sourceSettings). A resolução da câmera conta pela que vai ao
// aparelho: trocar uma que ele não aceita por "Automática" não reabre a câmera no ar. O áudio do
// NDI recria a fonte: o receptor escolhe na criação se recebe o som (ObsNdiCapture).
QVariantMap InputsController::engineSettings(const Input &input) const
{
    QVariantMap settings = FrameFits::sourceSettings(BrowserSource::engineSettings(VideoLoop::sourceSettings(input)));
    if (input.kind == InputKind::Stream)
        settings = StreamSource::connectionSettings(settings);
    if (input.kind == InputKind::Camera) {
        const QString device = input.settings.value(QStringLiteral("device")).toString();
        settings.insert(CameraResolution::key(), effectiveResolution(device, CameraResolution::of(input)));
    }
    return settings;
}

bool InputsController::affectsSource(const Input &before, const Input &after) const
{
    return engineSettings(before) != engineSettings(after)
        || before.secret != after.secret
        || before.slide != after.slide;
}

void InputsController::applyInPlace(const Input &before, const Input &after)
{
    if (VideoLoop::changed(before, after))
        m_engine->setMediaLooping(after.id, VideoLoop::of(after));
    if (before.image != after.image)
        m_engine->setInputImage(after.id, after.image);
    if (FrameFits::changed(before, after))
        m_engine->setInputFrameFit(after.id, FrameFits::of(after));
    if (before.placement != after.placement)
        m_engine->setInputPlacement(after.id, after.placement);
    if (before.audio != after.audio)
        m_engine->setInputAudio(after.id, after.audio);
    if (before.layers != after.layers)
        m_engine->setInputLayers(after.id, after.layers);
    if (after.kind == InputKind::Stream && StreamSource::receiveAudioChanged(before.settings, after.settings))
        m_engine->setInputStreamAudio(after.id, StreamSource::fromSettings(after.settings).receiveAudio);
}

// Camadas e gatilhos de outros inputs que usavam o removido deixam de usar.
void InputsController::forgetReferencesTo(InputId removed)
{
    const QList<Input> inputs = m_inputs->inputs();
    for (Input input : inputs) {
        const QList<InputLayer> layersBefore = input.layers;
        if (!InputReferences::forget(input, removed))
            continue;
        m_inputs->replace(input);
        if (input.layers != layersBefore)
            m_engine->setInputLayers(input.id, input.layers);
    }
}

QString InputsController::problemWith(const Input &input) const
{
    if (const QString unusable = InputAvailability::problem(input.kind, m_engine); !unusable.isEmpty())
        return unusable;
    const QString error = InputDraft::validate(input);
    if (!error.isEmpty())
        return error;
    if (const Input *other = StreamUrl::portTakenBy(input, m_inputs->inputs()))
        return tr("A porta %1 já recebe o input “%2”. Use outra porta.")
            .arg(StreamUrl::portOf(StreamSource::fromSettings(input.settings).url))
            .arg(other->name);
    return LayerRules::validate(input, m_inputs->inputs());
}

// Rascunho sem senha digitada (só o nome mudou, por exemplo): fica a senha e a chave do cofre
// que o input já tinha. A chave vem do input mesmo quando o rascunho é de antes de a senha ser
// guardada (painel aberto, senha digitada agora): senão cada aplicação criaria uma chave nova.
void InputsController::keepSecret(Input &input, const Input &current, const QVariantMap &draft)
{
    if (!InputDraft::changesSecret(draft))
        input.secret = current.secret;
    const QString secretIdKey = QStringLiteral("secretId");
    if (input.kind == InputKind::Stream && !input.settings.contains(secretIdKey) && current.settings.contains(secretIdKey))
        input.settings.insert(secretIdKey, current.settings.value(secretIdKey));
}

bool InputsController::accept(Input &input, const QVariantMap &draft)
{
    QString error = problemWith(input);
    if (error.isEmpty() && m_secrets && InputDraft::changesSecret(draft))
        error = m_secrets->save(input);
    setLastError(error);
    return error.isEmpty();
}

void InputsController::setLastError(const QString &error)
{
    if (m_lastError == error)
        return;
    m_lastError = error;
    emit lastErrorChanged();
}

} // namespace fourclip
