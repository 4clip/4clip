#include "ApiState.h"

#include "ApiAudioState.h"
#include "ApiInputs.h"
#include "ApiTransitionState.h"
#include "AudioModel.h"
#include "AudioSettingsController.h"
#include "BrowserSource.h"
#include "InputModel.h"
#include "InputSignal.h"
#include "MultiCorderController.h"
#include "OutputController.h"
#include "OverlayController.h"
#include "PluginRegistry.h"
#include "ReplayController.h"
#include "SwitcherController.h"
#include "TransitionsController.h"

#include <QJsonArray>

#include <algorithm>
#include <utility>

namespace fourclip {

namespace {

const QString ActiveKey = QStringLiteral("active");
const QString InputKey = QStringLiteral("input");
const QString InputsKey = QStringLiteral("inputs");
const QString StateKey = QStringLiteral("state");
const QString ProjectKey = QStringLiteral("project");

void insertAll(QJsonObject &into, const QJsonObject &from)
{
    for (auto it = from.constBegin(); it != from.constEnd(); ++it)
        into.insert(it.key(), it.value());
}

QJsonValue portOrNull(int port)
{
    return port > 0 ? QJsonValue(port) : QJsonValue(QJsonValue::Null);
}

// Campos do state que não são eventos (os eventos entram por eventNames()).
const QStringList &stateOnlyKeys()
{
    static const QStringList keys{QStringLiteral("host"), QStringLiteral("httpPort"), QStringLiteral("wsPort"),
                                  QStringLiteral("type"), QStringLiteral("state")};
    return keys;
}

} // namespace

ApiState::ApiState(ApiTargets targets, QObject *parent)
    : QObject(parent)
    , m_targets(targets)
{
    Q_ASSERT(targets.inputs && targets.switcher && targets.overlays && targets.output);
    for (const Event &each : events())
        m_last.insert(each.name, (this->*each.producer)());
    watchControllers();
    watchInputs();
    watchAudio();
    watchPlugins();
}

const QList<ApiState::Event> &ApiState::events()
{
    static const QList<Event> table{
        {ProjectKey, &ApiState::projectData},
        {QStringLiteral("program"), &ApiState::programData},
        {QStringLiteral("preview"), &ApiState::previewData},
        {QStringLiteral("overlays"), &ApiState::overlaysData},
        {QStringLiteral("ftb"), &ApiState::ftbData},
        {QStringLiteral("recording"), &ApiState::recordingData},
        {QStringLiteral("streaming"), &ApiState::streamingData},
        {QStringLiteral("multiCorder"), &ApiState::multiCorderData},
        {QStringLiteral("replay"), &ApiState::replayData},
        {QStringLiteral("inputs"), &ApiState::inputsData},
        {QStringLiteral("audio"), &ApiState::audioData},
        {QStringLiteral("transitions"), &ApiState::transitionsData},
    };
    return table;
}

QStringList ApiState::eventNames()
{
    QStringList names;
    for (const Event &each : events())
        names.append(each.name);
    return names;
}

bool ApiState::isReservedKey(const QString &key)
{
    return eventNames().contains(key) || stateOnlyKeys().contains(key);
}

void ApiState::publishExternal(const QString &name, const QJsonObject &data)
{
    if (isReservedKey(name))
        return;
    emit eventOccurred(name, data);
}

void ApiState::setProject(const QString &name)
{
    if (m_project == name)
        return;
    m_project = name;
    refresh();
}

void ApiState::projectOpened(const QString &name)
{
    m_project = name;
    m_last.remove(ProjectKey); // o refresh manda o "project" de novo
    refresh();
}

void ApiState::setEndpoint(const ApiEndpoint &endpoint)
{
    m_endpoint = endpoint;
}

QJsonObject ApiState::identity() const
{
    return {{ProjectKey, m_project},
            {QStringLiteral("host"), m_endpoint.name},
            {QStringLiteral("httpPort"), portOrNull(m_endpoint.httpPort)},
            {QStringLiteral("wsPort"), portOrNull(m_endpoint.webSocketPort)}};
}

QJsonObject ApiState::state() const
{
    QJsonArray inputs;
    for (int row = 0; row < m_targets.inputs->count(); ++row) {
        QJsonObject input = inputAt(row);
        input.insert(StateKey, tally(m_targets.inputs->inputs().at(row).id));
        inputs.append(input);
    }
    QJsonObject json = identity();
    insertAll(json, {
        {QStringLiteral("program"), ApiInputs::reference(*m_targets.inputs, m_targets.switcher->programId())},
        {QStringLiteral("preview"), ApiInputs::reference(*m_targets.inputs, m_targets.switcher->previewId())},
        {QStringLiteral("overlays"), overlayList()},
        {QStringLiteral("ftb"), m_targets.switcher->fadeToBlack()},
        {QStringLiteral("recording"), m_targets.output->recording()},
        {QStringLiteral("streaming"), m_targets.output->streaming()},
        {InputsKey, inputs},
    });
    if (m_targets.multiCorder)
        json.insert(QStringLiteral("multiCorder"), m_targets.multiCorder->active());
    if (m_targets.replay)
        json.insert(QStringLiteral("replay"), m_targets.replay->active());
    if (m_targets.audio.available())
        json.insert(QStringLiteral("audio"), audioData());
    if (m_targets.transitions)
        json.insert(QStringLiteral("transitions"), transitionsData().value(QStringLiteral("transitions")));
    insertAll(json, pluginStates());
    return json;
}

QJsonObject ApiState::inputAt(int row) const
{
    const Input &input = m_targets.inputs->inputs().at(row);
    QJsonObject json{
        {QStringLiteral("id"), input.id},
        {QStringLiteral("number"), row + 1},
        {QStringLiteral("name"), input.name},
        {QStringLiteral("kind"), ApiInputs::kindKey(input.kind)},
    };
    if (input.kind == InputKind::Browser) // a página que o input mostra
        json.insert(QStringLiteral("url"), BrowserSource::fromSettings(input.settings).url);
    // Só os inputs que recebem pela rede: "connecting", "live", "lost" ou "failed" (com o motivo
    // em "reason", ex.: "port_in_use", "address_missing").
    const auto signal = InputSignal::Value(m_targets.inputs->signalOf(input.id));
    if (const QString key = InputSignal::key(signal); !key.isEmpty())
        json.insert(QStringLiteral("signal"), key);
    if (const QString reason = InputSignal::reason(signal); !reason.isEmpty())
        json.insert(QStringLiteral("reason"), reason);
    return json;
}

void ApiState::watchControllers()
{
    SwitcherController *switcher = m_targets.switcher;
    connect(switcher, &SwitcherController::programIdChanged, this, &ApiState::refresh);
    connect(switcher, &SwitcherController::previewIdChanged, this, &ApiState::refresh);
    connect(switcher, &SwitcherController::fadeToBlackChanged, this, &ApiState::refresh);
    connect(m_targets.overlays, &OverlayController::channelsChanged, this, &ApiState::refresh);
    connect(m_targets.output, &OutputController::recordingChanged, this, &ApiState::refresh);
    connect(m_targets.output, &OutputController::streamingChanged, this, &ApiState::refresh);
    if (m_targets.transitions)
        connect(m_targets.transitions, &TransitionsController::buttonsChanged, this, &ApiState::refresh);
    watchCaptures();
}

void ApiState::watchCaptures()
{
    if (m_targets.multiCorder)
        connect(m_targets.multiCorder, &MultiCorderController::activeChanged, this, &ApiState::refresh);
    if (m_targets.replay)
        connect(m_targets.replay, &ReplayController::activeChanged, this, &ApiState::refresh);
}

// Só o que a API mostra (nome, número, tipo, sinal do stream). Posição de mídia muda várias vezes por segundo
// e não interessa aqui.
void ApiState::watchInputs()
{
    InputModel *inputs = m_targets.inputs;
    connect(inputs, &QAbstractItemModel::modelReset, this, &ApiState::refresh);
    connect(inputs, &QAbstractItemModel::rowsInserted, this, &ApiState::refresh);
    connect(inputs, &QAbstractItemModel::rowsRemoved, this, &ApiState::refresh);
    connect(inputs, &QAbstractItemModel::rowsMoved, this, &ApiState::refresh);
    connect(inputs, &QAbstractItemModel::dataChanged, this,
            [this](const QModelIndex &, const QModelIndex &, const QList<int> &roles) {
                static const QList<int> shown{InputModel::NameRole, InputModel::NumberRole, InputModel::KindRole,
                                               InputModel::SignalRole};
                const bool relevant = roles.isEmpty()
                    || std::any_of(roles.cbegin(), roles.cend(), [](int role) { return shown.contains(role); });
                if (relevant)
                    refresh();
            });
}

// Volume, mudo, nome e buses; os medidores (LevelLeft/LevelRight) mudam o tempo todo e não
// interessam aqui.
void ApiState::watchAudio()
{
    if (!m_targets.audio.available())
        return;
    AudioModel *channels = m_targets.audio.channels;
    connect(channels, &QAbstractItemModel::modelReset, this, &ApiState::refresh);
    connect(channels, &QAbstractItemModel::dataChanged, this,
            [this](const QModelIndex &, const QModelIndex &, const QList<int> &roles) {
                static const QList<int> shown{AudioModel::NameRole, AudioModel::VolumeDbRole, AudioModel::MutedRole,
                                              AudioModel::MixesRole};
                if (roles.isEmpty() || std::any_of(roles.cbegin(), roles.cend(), [](int role) { return shown.contains(role); }))
                    refresh();
            });
    connect(m_targets.audio.settings, &AudioSettingsController::changed, this, &ApiState::refresh);
}

// Hoje só o PluginRegistry publica estados (o "hymnal" do Meu Hinário e o "bible" da Bíblia).
void ApiState::watchPlugins()
{
    if (!m_targets.plugins)
        return;
    m_lastPluginStates = pluginStates();
    connect(m_targets.plugins, &PluginRegistry::apiStatesChanged, this, &ApiState::refreshPluginStates);
}

// Chave que sumiu (plugin desativado, nenhum input Hinário): o evento leva null.
void ApiState::refreshPluginStates()
{
    const QJsonObject now = pluginStates();
    QStringList keys = now.keys() + m_lastPluginStates.keys();
    keys.removeDuplicates();
    const QJsonObject previous = std::exchange(m_lastPluginStates, now);
    for (const QString &key : std::as_const(keys)) {
        if (previous.value(key) != now.value(key))
            emit eventOccurred(key, {{key, now.contains(key) ? now.value(key) : QJsonValue(QJsonValue::Null)}});
    }
}

QJsonObject ApiState::pluginStates() const
{
    QJsonObject states = m_targets.plugins ? m_targets.plugins->apiStates() : QJsonObject();
    for (const QString &key : states.keys()) {
        if (isReservedKey(key))
            states.remove(key);
    }
    return states;
}

void ApiState::refresh()
{
    for (const Event &each : events()) {
        const QJsonObject data = (this->*each.producer)();
        if (m_last.value(each.name) == data)
            continue;
        m_last.insert(each.name, data);
        emit eventOccurred(each.name, data);
    }
}

QJsonObject ApiState::projectData() const
{
    return {{ProjectKey, m_project}};
}

QJsonObject ApiState::programData() const
{
    return {{InputKey, ApiInputs::reference(*m_targets.inputs, m_targets.switcher->programId())}};
}

QJsonObject ApiState::previewData() const
{
    return {{InputKey, ApiInputs::reference(*m_targets.inputs, m_targets.switcher->previewId())}};
}

QJsonObject ApiState::overlaysData() const
{
    return {{QStringLiteral("overlays"), overlayList()}};
}

QJsonObject ApiState::ftbData() const
{
    return {{ActiveKey, m_targets.switcher->fadeToBlack()}};
}

QJsonObject ApiState::recordingData() const
{
    return {{ActiveKey, m_targets.output->recording()}};
}

QJsonObject ApiState::streamingData() const
{
    return {{ActiveKey, m_targets.output->streaming()}};
}

QJsonObject ApiState::multiCorderData() const
{
    return {{ActiveKey, m_targets.multiCorder && m_targets.multiCorder->active()}};
}

QJsonObject ApiState::replayData() const
{
    return {{ActiveKey, m_targets.replay && m_targets.replay->active()}};
}

// O tally de cada input vem nos eventos program/preview/overlays; aqui só a lista em si.
QJsonObject ApiState::inputsData() const
{
    QJsonArray inputs;
    for (int row = 0; row < m_targets.inputs->count(); ++row)
        inputs.append(inputAt(row));
    return {{InputsKey, inputs}};
}

QJsonObject ApiState::audioData() const
{
    return ApiAudioState::data(m_targets.audio);
}

QJsonObject ApiState::transitionsData() const
{
    return ApiTransitionState::data(m_targets.transitions);
}

QJsonValue ApiState::overlayList() const
{
    QJsonArray overlays;
    for (InputId id : m_targets.overlays->channels())
        overlays.append(ApiInputs::reference(*m_targets.inputs, id));
    return overlays;
}

QString ApiState::tally(int inputId) const
{
    const auto &overlays = m_targets.overlays->channels();
    if (inputId == m_targets.switcher->programId()
        || std::find(overlays.cbegin(), overlays.cend(), inputId) != overlays.cend())
        return QStringLiteral("program");
    if (inputId == m_targets.switcher->previewId())
        return QStringLiteral("preview");
    return QStringLiteral("off");
}

} // namespace fourclip
