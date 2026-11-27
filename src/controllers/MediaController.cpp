#include "MediaController.h"

#include "InputModel.h"
#include "MediaTime.h"
#include "PluginActions.h"
#include "VideoLoop.h"

#include <algorithm>

namespace fourclip {

namespace {

bool hasMedia(InputKind::Value kind)
{
    return kind == InputKind::Video || kind == InputKind::List || kind == InputKind::Slides
        || kind == InputKind::Plugin;
}

bool hasTimeline(InputKind::Value kind)
{
    return kind == InputKind::Video || kind == InputKind::List;
}

bool isSequence(InputKind::Value kind)
{
    return kind == InputKind::List || kind == InputKind::Slides;
}

const QList<int> &watchedRoles()
{
    static const QList<int> roles{InputModel::KindRole, InputModel::SettingsRole,
                                  InputModel::SequenceIndexRole, InputModel::SequenceCountRole,
                                  InputModel::MediaPositionRole, InputModel::MediaDurationRole,
                                  InputModel::MediaStateRole};
    return roles;
}

} // namespace

MediaController::MediaController(Engine *engine, InputModel *inputs, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_inputs(inputs)
{
    Q_ASSERT(m_engine && m_inputs);
    connect(m_inputs, &QAbstractItemModel::dataChanged, this,
            [this](const QModelIndex &first, const QModelIndex &last, const QList<int> &roles) {
                onDataChanged(first.row(), last.row(), roles);
            });
    connect(m_inputs, &QAbstractItemModel::modelReset, this, &MediaController::announceAll);
}

void MediaController::playPause(int inputId)
{
    if (const Media m = media(inputId); m.input && hasTimeline(m.input->kind))
        m_engine->mediaCommand(inputId, MediaCommand::PlayPause);
}

void MediaController::restart(int inputId)
{
    if (const Media m = media(inputId); m.input && hasTimeline(m.input->kind))
        m_engine->mediaCommand(inputId, MediaCommand::Restart);
}

void MediaController::seek(int inputId, int positionMs)
{
    const Media m = media(inputId);
    if (m.input && hasTimeline(m.input->kind) && m.durationMs > 0)
        m_engine->seekMedia(inputId, std::clamp(positionMs, 0, m.durationMs));
}

void MediaController::next(int inputId)
{
    const Media m = media(inputId);
    if (!m.input)
        return;
    if (m.input->kind == InputKind::Plugin)
        stepPlugin(inputId, +1);
    else if (isSequence(m.input->kind))
        m_engine->stepSequence(inputId, +1);
    else if (m.durationMs > 0)
        m_engine->seekMedia(inputId, m.durationMs);
}

void MediaController::previous(int inputId)
{
    const Media m = media(inputId);
    if (!m.input)
        return;
    if (m.input->kind == InputKind::Plugin) {
        stepPlugin(inputId, -1);
        return;
    }
    const bool restartItem = m.input->kind == InputKind::Video
                             || (m.input->kind == InputKind::List && m.positionMs > RestartThresholdMs);
    if (restartItem)
        m_engine->mediaCommand(inputId, MediaCommand::Restart);
    else
        m_engine->stepSequence(inputId, -1);
}

void MediaController::first(int inputId)
{
    const Media m = media(inputId);
    if (!m.input)
        return;
    if (m.input->kind == InputKind::Plugin) {
        if (m_plugins)
            m_plugins->first(inputId);
    } else if (isSequence(m.input->kind) && m.itemIndex > 0) {
        m_engine->stepSequence(inputId, -m.itemIndex);
    } else if (m.input->kind == InputKind::List) {
        m_engine->mediaCommand(inputId, MediaCommand::Restart);
    }
}

void MediaController::stepPlugin(InputId inputId, int delta)
{
    if (m_plugins)
        m_plugins->step(inputId, delta);
}

void MediaController::toggleLoop(int inputId)
{
    const Input *input = m_inputs->find(inputId);
    if (!input || !VideoLoop::appliesTo(*input))
        return;
    const bool looping = !VideoLoop::of(*input);
    m_inputs->setSetting(inputId, VideoLoop::key(), looping);
    m_engine->setMediaLooping(inputId, looping);
}

QVariantMap MediaController::status(int inputId) const
{
    const Media m = media(inputId);
    if (!m.input)
        return {};
    const bool seekable = hasTimeline(m.input->kind) && m.durationMs > 0;
    const int position = std::clamp(m.positionMs, 0, std::max(m.durationMs, 0));
    return {
        {QStringLiteral("timeline"), hasTimeline(m.input->kind)},
        {QStringLiteral("stepping"), isSequence(m.input->kind)},
        {QStringLiteral("slides"), m.input->kind == InputKind::Slides},
        {QStringLiteral("pluginSteps"), m.input->kind == InputKind::Plugin},
        {QStringLiteral("playing"), m.state == MediaState::Playing},
        {QStringLiteral("looping"), VideoLoop::of(*m.input)},
        {QStringLiteral("loopable"), VideoLoop::appliesTo(*m.input)},
        {QStringLiteral("seekable"), seekable},
        {QStringLiteral("durationMs"), m.durationMs},
        {QStringLiteral("progress"), seekable ? double(position) / m.durationMs : 0.0},
        {QStringLiteral("elapsedText"), seekable ? MediaTime::format(position) : QString()},
        {QStringLiteral("durationText"), seekable ? MediaTime::format(m.durationMs) : QString()},
        {QStringLiteral("remainingText"),
         seekable ? QStringLiteral("-") + MediaTime::format(m.durationMs - position) : QString()},
        {QStringLiteral("itemNumber"), m.itemCount > 0 ? m.itemIndex + 1 : 0},
        {QStringLiteral("itemCount"), m.itemCount},
    };
}

MediaController::Media MediaController::media(InputId id) const
{
    const Input *input = m_inputs->find(id);
    if (!input || !hasMedia(input->kind))
        return {};
    const QModelIndex index = m_inputs->index(m_inputs->rowOf(id));
    const auto role = [&](InputModel::Role r) { return m_inputs->data(index, r).toInt(); };
    // Input de plugin só tem barra quando o plugin informou a posição.
    if (input->kind == InputKind::Plugin && role(InputModel::SequenceCountRole) <= 0)
        return {};
    return {input,
            role(InputModel::MediaPositionRole),
            role(InputModel::MediaDurationRole),
            MediaState(role(InputModel::MediaStateRole)),
            role(InputModel::SequenceIndexRole),
            role(InputModel::SequenceCountRole)};
}

void MediaController::onDataChanged(int firstRow, int lastRow, const QList<int> &roles)
{
    const bool relevant = roles.isEmpty()
                          || std::any_of(roles.cbegin(), roles.cend(),
                                         [](int role) { return watchedRoles().contains(role); });
    if (!relevant)
        return;
    const QList<Input> &all = m_inputs->inputs();
    for (int row = std::max(firstRow, 0); row <= lastRow && row < all.size(); ++row)
        emit changed(all.at(row).id);
}

void MediaController::announceAll()
{
    for (const Input &input : m_inputs->inputs())
        emit changed(input.id);
}

} // namespace fourclip
