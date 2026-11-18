#include "InputsController.h"

#include "InputCatalog.h"
#include "InputDraft.h"
#include "InputModel.h"
#include "InputReferences.h"
#include "LayerRules.h"
#include "Logging.h"
#include "MediaItem.h"
#include "SlideDeck.h"
#include "OverlayController.h"
#include "Placement.h"

#include <QHash>
#include "SwitcherController.h"

namespace take {

InputsController::InputsController(Engine *engine, InputModel *inputs, SwitcherController *switcher,
                                   OverlayController *overlays, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_inputs(inputs)
    , m_switcher(switcher)
    , m_overlays(overlays)
{
    Q_ASSERT(engine && inputs && switcher && overlays);
}

QVariantList InputsController::kinds() const
{
    QVariantList result;
    for (const InputKindInfo &info : InputCatalog::all()) {
        result.append(QVariantMap{
            {QStringLiteral("kind"), int(info.kind)},
            {QStringLiteral("name"), InputKind::displayName(info.kind)},
            {QStringLiteral("category"), info.category},
            {QStringLiteral("available"), info.unavailableReason.isEmpty()},
            {QStringLiteral("reason"), info.unavailableReason},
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
    const Input input = InputDraft::toInput(draft, m_inputs->nextId());
    if (!accept(input))
        return NoInput;

    m_inputs->append(input);
    m_engine->addInput(input);
    qCInfo(lcSwitcher) << "Input adicionado:" << input.id << input.name;
    emit inputAdded(input.id);
    return input.id;
}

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
    if (!accept(input))
        return false;

    const Input before = *current;
    m_inputs->replace(input);
    // Nome, abas da grade e abas das propriedades não recriam a fonte (uma câmera no ar
    // não pisca); só a configuração da fonte e o texto recriam.
    if (affectsSource(before, input))
        m_engine->updateInput(input);
    else
        applyTabs(before, input);
    return true;
}

int InputsController::duplicate(int inputId)
{
    const Input *original = m_inputs->find(inputId);
    if (!original)
        return NoInput;

    QVariantMap draft = InputDraft::fromInput(*original);
    draft.insert(QStringLiteral("name"), tr("%1 (cópia)").arg(original->name));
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

QVariantMap InputsController::draftFor(int inputId) const
{
    const Input *input = m_inputs->find(inputId);
    return input ? InputDraft::fromInput(*input) : QVariantMap();
}

QVariantMap InputsController::newDraft(int kind) const
{
    const auto value = static_cast<InputKind::Value>(kind);
    Input input;
    input.kind = value;
    input.name = InputDraft::defaultName(value, m_inputs->countOfKind(value) + 1);
    return InputDraft::fromInput(input);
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

int InputsController::pdfPageCount(const QString &file) const
{
    return SlideDeck::pageCount(file);
}

QVariantList InputsController::devices(int kind) const
{
    QVariantList result;
    if (!m_engine)
        return result;
    for (const DeviceInfo &device : m_engine->devices(static_cast<InputKind::Value>(kind)))
        result.append(QVariantMap{{QStringLiteral("id"), device.id}, {QStringLiteral("name"), device.name}});
    return result;
}

bool InputsController::hasAudio(int kind) const
{
    return InputKind::hasAudio(static_cast<InputKind::Value>(kind));
}

bool InputsController::affectsSource(const Input &before, const Input &after)
{
    return before.settings != after.settings || before.slide.title != after.slide.title
        || before.slide.body != after.slide.body;
}

void InputsController::applyTabs(const Input &before, const Input &after)
{
    if (before.image != after.image)
        m_engine->setInputImage(after.id, after.image);
    if (before.placement != after.placement)
        m_engine->setInputPlacement(after.id, after.placement);
    if (before.audio != after.audio)
        m_engine->setInputAudio(after.id, after.audio);
    if (before.layers != after.layers)
        m_engine->setInputLayers(after.id, after.layers);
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
    const QString error = InputDraft::validate(input);
    return error.isEmpty() ? LayerRules::validate(input, m_inputs->inputs()) : error;
}

bool InputsController::accept(const Input &input)
{
    const QString error = problemWith(input);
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

} // namespace take
