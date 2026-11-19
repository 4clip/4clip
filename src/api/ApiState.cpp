#include "ApiState.h"

#include "ApiAudioState.h"
#include "ApiInputs.h"
#include "ApiTransitionState.h"
#include "AudioModel.h"
#include "AudioSettingsController.h"
#include "InputModel.h"
#include "InputSignal.h"
#include "MultiCorderController.h"
#include "OutputController.h"
#include "OverlayController.h"
#include "ReplayController.h"
#include "SwitcherController.h"
#include "TransitionsController.h"

#include <QJsonArray>

#include <algorithm>

namespace take {

namespace {

const QString ActiveKey = QStringLiteral("active");
const QString InputKey = QStringLiteral("input");
const QString InputsKey = QStringLiteral("inputs");
const QString StateKey = QStringLiteral("state");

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
}

const QList<ApiState::Event> &ApiState::events()
{
    static const QList<Event> table{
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

void ApiState::publishExternal(const QString &name, const QJsonObject &data)
{
    if (eventNames().contains(name))
        return;
    emit eventOccurred(name, data);
}

QJsonObject ApiState::state() const
{
    QJsonArray inputs;
    for (int row = 0; row < m_targets.inputs->count(); ++row) {
        QJsonObject input = inputAt(row);
        input.insert(StateKey, tally(m_targets.inputs->inputs().at(row).id));
        inputs.append(input);
    }
    QJsonObject json{
        {QStringLiteral("program"), ApiInputs::reference(*m_targets.inputs, m_targets.switcher->programId())},
        {QStringLiteral("preview"), ApiInputs::reference(*m_targets.inputs, m_targets.switcher->previewId())},
        {QStringLiteral("overlays"), overlayList()},
        {QStringLiteral("ftb"), m_targets.switcher->fadeToBlack()},
        {QStringLiteral("recording"), m_targets.output->recording()},
        {QStringLiteral("streaming"), m_targets.output->streaming()},
        {InputsKey, inputs},
    };
    if (m_targets.multiCorder)
        json.insert(QStringLiteral("multiCorder"), m_targets.multiCorder->active());
    if (m_targets.replay)
        json.insert(QStringLiteral("replay"), m_targets.replay->active());
    if (m_targets.audio.available())
        json.insert(QStringLiteral("audio"), audioData());
    if (m_targets.transitions)
        json.insert(QStringLiteral("transitions"), transitionsData().value(QStringLiteral("transitions")));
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
    // Só os inputs que recebem pela rede: "connecting", "live" ou "lost".
    const QString signal = InputSignal::key(InputSignal::Value(m_targets.inputs->signalOf(input.id)));
    if (!signal.isEmpty())
        json.insert(QStringLiteral("signal"), signal);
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

} // namespace take
