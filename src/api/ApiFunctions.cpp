#include "ApiFunctions.h"

#include "ApiAudioFunctions.h"
#include "ApiInputs.h"
#include "ApiPluginFunctions.h"
#include "ApiTransitionFunctions.h"
#include "BrowserController.h"
#include "InputModel.h"
#include "ItemStep.h"
#include "Logging.h"
#include "MediaController.h"
#include "MultiCorderController.h"
#include "OutputController.h"
#include "OverlayController.h"
#include "PluginRegistry.h"
#include "ReplayController.h"
#include "SwitcherController.h"

namespace fourclip {

namespace {

const QString InputKey = QStringLiteral("input");
const QString TransitionKey = QStringLiteral("transition");
const QString DurationKey = QStringLiteral("duration");

// Executa `action` e devolve a recusa que o controlador avisou (sinal failed) como erro.
template<typename Controller>
ApiResult refusalOf(Controller *controller, const std::function<void()> &action)
{
    QString refusal;
    const QMetaObject::Connection watch = QObject::connect(
        controller, &Controller::failed, controller, [&refusal](const QString &message) { refusal = message; });
    action();
    QObject::disconnect(watch);
    return refusal.isEmpty() ? ApiResult::success() : ApiResult::failure(refusal);
}

} // namespace

QJsonObject ApiResult::toJson() const
{
    QJsonObject json = fields;
    json.insert(QStringLiteral("ok"), ok);
    if (!ok)
        json.insert(QStringLiteral("error"), error);
    if (!code.isEmpty())
        json.insert(QStringLiteral("code"), code);
    return json;
}

ApiFunctions::ApiFunctions(ApiTargets targets)
    : m_targets(targets)
{
    Q_ASSERT(targets.inputs && targets.switcher && targets.overlays && targets.output && targets.media);
    addSwitcherFunctions();
    addOverlayFunctions();
    addOutputFunctions();
    addMediaFunctions();
    addCaptureFunctions();
    addAudioFunctions();
    addTransitionFunctions();
    addPluginFunctions();
    addBrowserFunctions();
}

ApiFunctions::~ApiFunctions() = default;

ApiResult ApiFunctions::execute(const QString &name, const ApiParams &params, ApiPermissions granted)
{
    const auto entry = m_functions.constFind(name.trimmed().toLower());
    if (entry == m_functions.cend())
        return ApiResult::failure(tr("Função desconhecida: %1").arg(name));
    if (!granted.testFlag(entry->permission)) {
        qCDebug(lcApi) << "Função" << name << "recusada: o token não tem" << apiPermissionKey(entry->permission);
        return ApiResult::forbidden(tr("Este token não tem permissão para %1.").arg(name));
    }
    const ApiResult result = entry->function(params);
    qCDebug(lcApi) << "Função" << name << params << "→" << result.ok << result.error;
    return result;
}

std::optional<ApiPermission> ApiFunctions::permissionOf(const QString &name) const
{
    const auto entry = m_functions.constFind(name.trimmed().toLower());
    if (entry == m_functions.cend())
        return std::nullopt;
    return entry->permission;
}

void ApiFunctions::add(const QString &name, ApiPermission permission, Function function)
{
    m_functions.insert(name.toLower(), {permission, std::move(function)});
}

void ApiFunctions::addSwitcherFunctions()
{
    SwitcherController *switcher = m_targets.switcher;
    const auto quickPlay = [this, switcher](const ApiParams &p) {
        return transition(p, [switcher] { switcher->quickPlay(); });
    };
    add(QStringLiteral("Cut"), ApiPermission::Inputs, [this, switcher](const ApiParams &p) {
        return transition(p, [switcher] { switcher->cut(); });
    });
    add(QStringLiteral("QuickPlay"), ApiPermission::Inputs, quickPlay);
    add(QStringLiteral("Fade"), ApiPermission::Inputs, [this](const ApiParams &p) { return fade(p); });
    add(QStringLiteral("Transition"), ApiPermission::Inputs, [this](const ApiParams &p) { return namedTransition(p); });
    add(QStringLiteral("PreviewInput"), ApiPermission::Inputs, [this, switcher](const ApiParams &p) {
        return requireInput(p, [switcher](InputId id) { switcher->selectPreview(id); });
    });
    add(QStringLiteral("CutDirect"), ApiPermission::Inputs, [this, switcher](const ApiParams &p) {
        return requireInput(p, [switcher](InputId id) { switcher->cutDirect(id); });
    });
    add(QStringLiteral("FadeToBlack"), ApiPermission::Inputs, [switcher](const ApiParams &) {
        switcher->toggleFadeToBlack();
        return ApiResult::success();
    });
}

// OverlayInput1 (liga/desliga), OverlayInput1In, OverlayInput1Out... e OverlayInputAllOff.
void ApiFunctions::addOverlayFunctions()
{
    OverlayController *overlays = m_targets.overlays;
    for (int channel = 0; channel < OverlayChannelCount; ++channel) {
        const QString name = QStringLiteral("OverlayInput%1").arg(channel + 1);
        add(name, ApiPermission::Inputs, [this, channel](const ApiParams &p) { return toggleOverlay(channel, p); });
        add(name + QStringLiteral("In"), ApiPermission::Inputs, [this, channel](const ApiParams &p) { return overlayIn(channel, p); });
        add(name + QStringLiteral("Out"), ApiPermission::Inputs, [overlays, channel](const ApiParams &) {
            overlays->clear(channel);
            return ApiResult::success();
        });
    }
    add(QStringLiteral("OverlayInputAllOff"), ApiPermission::Inputs, [overlays](const ApiParams &) {
        for (int each = 0; each < OverlayChannelCount; ++each)
            overlays->clear(each);
        return ApiResult::success();
    });
    addRetiredOverlayFunctions();
}

// Integrações feitas quando havia 4 canais: o OverlayInput4 recusa com o motivo, não "desconhecida".
void ApiFunctions::addRetiredOverlayFunctions()
{
    for (int number = OverlayChannelCount + 1; number <= LegacyOverlayChannelCount; ++number) {
        const QString name = QStringLiteral("OverlayInput%1").arg(number);
        const auto refuse = [number](const ApiParams &) {
            return ApiResult::failure(tr("O overlay %1 não existe: o 4clip tem os overlays 1 a %2.")
                                          .arg(number)
                                          .arg(OverlayChannelCount));
        };
        for (const QString &suffix : {QString(), QStringLiteral("In"), QStringLiteral("Out")})
            add(name + suffix, ApiPermission::Inputs, refuse);
    }
}

void ApiFunctions::addOutputFunctions()
{
    OutputController *output = m_targets.output;
    add(QStringLiteral("StartRecording"), ApiPermission::Broadcast, [this, output](const ApiParams &) {
        return startOutput(output->recording(), &OutputController::toggleRecording);
    });
    add(QStringLiteral("StopRecording"), ApiPermission::Broadcast, [this, output](const ApiParams &) {
        return stopOutput(output->recording(), &OutputController::toggleRecording);
    });
    add(QStringLiteral("StartStreaming"), ApiPermission::Broadcast, [this, output](const ApiParams &) {
        return startOutput(output->streaming(), &OutputController::toggleStreaming);
    });
    add(QStringLiteral("StopStreaming"), ApiPermission::Broadcast, [this, output](const ApiParams &) {
        return stopOutput(output->streaming(), &OutputController::toggleStreaming);
    });
}

void ApiFunctions::addMediaFunctions()
{
    add(QStringLiteral("NextItem"), ApiPermission::Inputs,
        [this](const ApiParams &p) { return moveItem(p, ItemStep::Move::Next); });
    add(QStringLiteral("PreviousItem"), ApiPermission::Inputs,
        [this](const ApiParams &p) { return moveItem(p, ItemStep::Move::Previous); });
    add(QStringLiteral("FirstItem"), ApiPermission::Inputs,
        [this](const ApiParams &p) { return moveItem(p, ItemStep::Move::First); });
}

// Nomes do vMix para o MultiCorder; o vMix não tem "salvar replay" num passo só (marca entrada
// e saída e exporta), então SaveReplay é do 4clip.
void ApiFunctions::addCaptureFunctions()
{
    if (MultiCorderController *multiCorder = m_targets.multiCorder) {
        add(QStringLiteral("StartMultiCorder"), ApiPermission::Broadcast, [multiCorder](const ApiParams &) {
            return refusalOf(multiCorder, [multiCorder] { multiCorder->start(); });
        });
        add(QStringLiteral("StopMultiCorder"), ApiPermission::Broadcast, [multiCorder](const ApiParams &) {
            multiCorder->stop();
            return ApiResult::success();
        });
    }
    if (ReplayController *replay = m_targets.replay) {
        add(QStringLiteral("SaveReplay"), ApiPermission::Broadcast, [replay](const ApiParams &) {
            return refusalOf(replay, [replay] { replay->save(); });
        });
    }
}

void ApiFunctions::addAudioFunctions()
{
    if (!m_targets.audio.available())
        return;
    m_audio = std::make_unique<ApiAudioFunctions>(m_targets.audio);
    m_audio->addTo([this](const QString &name, Function function) { add(name, ApiPermission::Audio, std::move(function)); });
}

void ApiFunctions::addTransitionFunctions()
{
    if (!m_targets.transitions)
        return;
    m_transitions = std::make_unique<ApiTransitionFunctions>(
        m_targets.transitions, [this](const ApiParams &p, const QString &name) { return runNamed(p, name); });
    m_transitions->addTo([this](const QString &name, Function function) { add(name, ApiPermission::Inputs, std::move(function)); });
}

// Mexem no que está no ar (letra do hinário), como NextItem: permissão Inputs. As consultas
// (HymnSearch) só leem: permissão Leitura.
void ApiFunctions::addPluginFunctions()
{
    if (!m_targets.plugins)
        return;
    m_plugins = std::make_unique<ApiPluginFunctions>(m_targets.plugins, m_targets.inputs);
    m_plugins->addTo([this](const QString &name, Function function) { add(name, ApiPermission::Inputs, std::move(function)); });
    m_plugins->addQueriesTo([this](const QString &name, Function function) { add(name, ApiPermission::Read, std::move(function)); });
}

// Recarregar a página não mexe no que está no ar: vale também durante uma transição.
void ApiFunctions::addBrowserFunctions()
{
    if (m_targets.browser)
        add(QStringLiteral("BrowserReload"), ApiPermission::Inputs, [this](const ApiParams &p) { return reloadBrowser(p); });
}

ApiResult ApiFunctions::reloadBrowser(const ApiParams &params)
{
    const InputParam input = inputParam(params);
    if (!input.given)
        return ApiResult::failure(tr("Esta função precisa do parâmetro input."));
    if (!input.error.isEmpty())
        return ApiResult::failure(input.error);
    if (!m_targets.browser->reload(input.id))
        return ApiResult::failure(tr("O input %1 não é um Navegador.").arg(m_targets.inputs->find(input.id)->name));
    return ApiResult::success();
}

ApiFunctions::InputParam ApiFunctions::inputParam(const ApiParams &params) const
{
    InputParam param;
    const auto value = params.constFind(InputKey);
    if (value == params.cend())
        return param;
    param.given = true;
    // "input=" vazio é erro, não "sem input": senão a função agiria no preview ao vivo.
    if (value->trimmed().isEmpty()) {
        param.error = tr("O parâmetro input está vazio.");
        return param;
    }
    param.id = ApiInputs::resolve(*m_targets.inputs, *value);
    if (param.id == NoInput)
        param.error = tr("Input não encontrado: %1").arg(*value);
    return param;
}

ApiResult ApiFunctions::requireInput(const ApiParams &params, const std::function<void(InputId)> &action)
{
    const InputParam input = inputParam(params);
    if (!input.given)
        return ApiResult::failure(tr("Esta função precisa do parâmetro input."));
    if (!input.error.isEmpty())
        return ApiResult::failure(input.error);
    if (m_targets.switcher->transitioning())
        return busy();
    action(input.id);
    return ApiResult::success();
}

// Com input, ele vai para o preview e a transição o leva ao ar (Cut&Input=2 no vMix).
ApiResult ApiFunctions::transition(const ApiParams &params, const std::function<void()> &start)
{
    const InputParam input = inputParam(params);
    if (!input.error.isEmpty())
        return ApiResult::failure(input.error);
    SwitcherController *switcher = m_targets.switcher;
    if (switcher->busy() || (input.given && switcher->transitioning()))
        return busy();
    if (input.given)
        switcher->selectPreview(input.id);
    start();
    return ApiResult::success();
}

// Como no vMix: sempre um Fade (nunca o Stinger de um botão ou a transição própria do input),
// com `Duration` em ms ou a duração padrão.
ApiResult ApiFunctions::fade(const ApiParams &params)
{
    int durationMs = TransitionSpec::DefaultDurationMs;
    if (params.contains(DurationKey)) {
        bool ok = false;
        durationMs = params.value(DurationKey).trimmed().toInt(&ok);
        if (!ok || durationMs <= 0)
            return ApiResult::failure(tr("Duração inválida: %1").arg(params.value(DurationKey)));
    }
    SwitcherController *switcher = m_targets.switcher;
    return transition(params, [switcher, durationMs] { switcher->fade(durationMs); });
}

// "Fade", "Stinger 2"... ou só o tipo ("Stinger" = o primeiro Stinger), como nos atalhos.
ApiResult ApiFunctions::namedTransition(const ApiParams &params)
{
    return runNamed(params, params.value(TransitionKey).trimmed());
}

ApiResult ApiFunctions::runNamed(const ApiParams &params, const QString &name)
{
    SwitcherController *switcher = m_targets.switcher;
    if (!switcher->hasTransition(name))
        return ApiResult::failure(tr("Transição desconhecida: %1").arg(name));
    return transition(params, [switcher, name] { switcher->runTransition(name); });
}

// Como no atalho: o input pedido (ou o do preview) entra no overlay; se já está, sai.
ApiResult ApiFunctions::toggleOverlay(int channel, const ApiParams &params)
{
    const InputParam input = inputParam(params);
    if (!input.error.isEmpty())
        return ApiResult::failure(input.error);
    const InputId target = input.given ? input.id : m_targets.switcher->previewId();
    OverlayController *overlays = m_targets.overlays;
    if (target == NoInput)
        overlays->clear(channel);
    else
        overlays->toggle(channel, target);
    return ApiResult::success();
}

ApiResult ApiFunctions::overlayIn(int channel, const ApiParams &params)
{
    const InputParam input = inputParam(params);
    if (!input.error.isEmpty())
        return ApiResult::failure(input.error);
    const InputId target = input.given ? input.id : m_targets.switcher->previewId();
    if (target == NoInput)
        return ApiResult::failure(tr("Nenhum input no preview para colocar no overlay."));
    OverlayController *overlays = m_targets.overlays;
    if (overlays->channels()[std::size_t(channel)] != target)
        overlays->toggle(channel, target);
    return ApiResult::success();
}

// O pedido pode ser recusado na hora (sem destino, sem pasta): a recusa vira o erro da função.
ApiResult ApiFunctions::startOutput(bool active, void (OutputController::*toggle)())
{
    if (active)
        return ApiResult::success();
    OutputController *output = m_targets.output;
    QString refusal;
    const QMetaObject::Connection watch = QObject::connect(
        output, &OutputController::failed, output, [&refusal](const QString &message) { refusal = message; });
    (output->*toggle)();
    QObject::disconnect(watch);
    return refusal.isEmpty() ? ApiResult::success() : ApiResult::failure(refusal);
}

ApiResult ApiFunctions::stopOutput(bool active, void (OutputController::*toggle)())
{
    if (active)
        (m_targets.output->*toggle)();
    return ApiResult::success();
}

// Próximo/anterior item, como as setas → / ← (ItemStep): o input pedido (a ação de próxima/
// anterior do plugin dele, senão a Lista ou os Slides); sem input, o que está no ar.
ApiResult ApiFunctions::moveItem(const ApiParams &params, ItemStep::Move move)
{
    const InputParam input = inputParam(params);
    if (!input.error.isEmpty())
        return ApiResult::failure(input.error);
    const ItemStep::Targets targets{m_targets.inputs, m_targets.media, m_targets.plugins};
    if (input.given) {
        ItemStep::onInput(targets, input.id, move);
        return ApiResult::success();
    }
    const InputId program = m_targets.switcher->programId();
    if (program == NoInput)
        return ApiResult::failure(tr("Nenhum input no ar."));
    ItemStep::onAir(targets, program, move);
    return ApiResult::success();
}

ApiResult ApiFunctions::busy()
{
    return ApiResult::failure(tr("Aguarde: uma transição está em andamento."));
}

} // namespace fourclip
