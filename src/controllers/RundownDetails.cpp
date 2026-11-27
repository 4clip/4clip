#include "RundownDetails.h"

#include "InputModel.h"
#include "RundownEditor.h"
#include "RundownModel.h"
#include "RundownTime.h"

#include <optional>

namespace fourclip {

namespace {

constexpr qint64 MsPerMinute = 60 * 1000;

// Vazio: NoFixedMinute (tira a hora); texto que não é horário: nada.
std::optional<int> optionalClock(const QString &text)
{
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty())
        return NoFixedMinute;
    const int minute = RundownTime::parseClock(trimmed);
    return minute < 0 ? std::nullopt : std::optional<int>(minute);
}

QString clockText(int minute)
{
    return minute == NoFixedMinute ? QString() : RundownTime::formatClock(minute * MsPerMinute);
}

QVariantList overlayList(const RundownOverlays &overlays)
{
    QVariantList list;
    for (const InputId input : overlays)
        list.append(input);
    return list;
}

} // namespace

RundownDetails::RundownDetails(Rundown &rundown, const InputModel *inputs, const RundownModel *model, Commit commit,
                               QObject *parent)
    : QObject(parent)
    , m_rundown(rundown)
    , m_inputs(inputs)
    , m_model(model)
    , m_commit(std::move(commit))
{
}

QVariantMap RundownDetails::item(int itemId) const
{
    const RundownItem *item = m_rundown.item(itemId);
    if (!item)
        return {};
    return {
        {QStringLiteral("itemId"), item->id},
        {QStringLiteral("inputId"), item->input},
        {QStringLiteral("title"), item->cue.isEmpty() ? modelData(itemId, RundownModel::NameRole) : QVariant(item->cue.label)},
        {QStringLiteral("startTime"), clockText(item->fixedMinute)},
        {QStringLiteral("airLimit"), item->airLimitMs > 0 ? RundownTime::formatDuration(item->airLimitMs) : QString()},
        {QStringLiteral("plannedDuration"), RundownTime::formatDuration(item->plannedMs)},
        {QStringLiteral("hasMedia"), modelData(itemId, RundownModel::HasMediaRole)},
        {QStringLiteral("plannedStart"), modelData(itemId, RundownModel::StartTimeRole)},
        {QStringLiteral("plannedEnd"), modelData(itemId, RundownModel::EndTimeRole)},
        {QStringLiteral("overlays"), overlayList(item->overlays)},
    };
}

QVariantMap RundownDetails::block(int blockId) const
{
    const RundownBlock *block = m_rundown.block(blockId);
    const int firstIndex = m_rundown.blockRange(blockId).first;
    if (!block || firstIndex < 0)
        return {};
    const RundownItemId first = m_rundown.items.at(firstIndex).id;
    return {
        {QStringLiteral("blockId"), block->id},
        {QStringLiteral("name"), block->name},
        {QStringLiteral("startTime"), clockText(block->fixedMinute)},
        {QStringLiteral("endTime"), clockText(block->endMinute)},
        {QStringLiteral("autoAdvance"), block->autoAdvance},
        {QStringLiteral("plannedTime"), modelData(first, RundownModel::BlockTimeRole)},
    };
}

QVariantList RundownDetails::overlayChoices(int itemId) const
{
    const RundownItem *item = m_rundown.item(itemId);
    QVariantList choices;
    for (int row = 0; item && row < m_inputs->rowCount(); ++row) {
        const QModelIndex index = m_inputs->index(row);
        const int input = m_inputs->data(index, InputModel::InputIdRole).toInt();
        if (input == item->input)
            continue;
        const QString number = QStringLiteral("%1").arg(m_inputs->data(index, InputModel::NumberRole).toInt(), 2, 10,
                                                        QLatin1Char('0'));
        choices.append(QVariantMap{{QStringLiteral("id"), input},
                                   {QStringLiteral("name"), number + QStringLiteral(" · ")
                                                                + m_inputs->data(index, InputModel::NameRole).toString()}});
    }
    return choices;
}

bool RundownDetails::setItemStartTime(int itemId, const QString &text)
{
    const std::optional<int> minute = optionalClock(text);
    if (!minute || !m_rundown.item(itemId))
        return false;
    return applied(RundownEditor(m_rundown).setItemFixedMinute(itemId, *minute));
}

bool RundownDetails::setItemAirLimit(int itemId, const QString &text)
{
    const QString trimmed = text.trimmed();
    const int ms = trimmed.isEmpty() ? 0 : RundownTime::parseDurationMs(trimmed);
    if (ms < 0 || !m_rundown.item(itemId))
        return false;
    return applied(RundownEditor(m_rundown).setAirLimitMs(itemId, ms));
}

bool RundownDetails::setItemPlannedDuration(int itemId, const QString &text)
{
    const int ms = RundownTime::parseDurationMs(text);
    if (ms <= 0 || !m_rundown.item(itemId))
        return false;
    return applied(RundownEditor(m_rundown).setPlannedMs(itemId, ms));
}

void RundownDetails::setItemOverlay(int itemId, int channel, int inputId)
{
    if (inputId != NoInput && !m_inputs->contains(inputId))
        return;
    applied(RundownEditor(m_rundown).setOverlay(itemId, channel, inputId));
}

bool RundownDetails::setBlockStartTime(int blockId, const QString &text)
{
    const std::optional<int> minute = optionalClock(text);
    if (!minute || !m_rundown.block(blockId))
        return false;
    return applied(RundownEditor(m_rundown).setFixedMinute(blockId, *minute));
}

bool RundownDetails::setBlockEndTime(int blockId, const QString &text)
{
    const std::optional<int> minute = optionalClock(text);
    if (!minute || !m_rundown.block(blockId))
        return false;
    return applied(RundownEditor(m_rundown).setEndMinute(blockId, *minute));
}

QVariant RundownDetails::modelData(RundownItemId id, int role) const
{
    const int row = int(m_model->order().indexOf(id));
    return row < 0 ? QVariant() : m_model->data(m_model->index(row), role);
}

// Sempre true: o texto era válido, mudando ou não.
bool RundownDetails::applied(bool changed)
{
    if (changed)
        m_commit();
    return true;
}

} // namespace fourclip
