#include "InputModel.h"

#include "MissingMedia.h"

#include <QUrl>

#include <algorithm>
#include <utility>

namespace fourclip {

namespace {

QString frameUrl(const QString &file)
{
    return file.isEmpty() ? QString() : QUrl::fromLocalFile(file).toString();
}

} // namespace

InputModel::InputModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int InputModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_inputs.size());
}

QVariant InputModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return {};

    const Input &input = m_inputs.at(index.row());
    switch (role) {
    case InputIdRole: return input.id;
    case NumberRole: return index.row() + 1;
    case Qt::DisplayRole:
    case NameRole: return input.name;
    case KindRole: return int(input.kind);
    case DetailRole: return input.detail;
    case SlideTitleRole: return input.slide.title;
    case SlideTextRole: return input.slide.body;
    case SlideLayoutRole: return SlideLayouts::name(input.slide.layout);
    case GroupsRole: return input.groups;
    case MutedRole: return input.muted;
    case SettingsRole: return input.settings;
    case SequenceIndexRole: return m_sequences.value(input.id, {-1, 0}).first;
    case SequenceCountRole: return m_sequences.value(input.id, {-1, 0}).second;
    case MediaPositionRole: return m_media.value(input.id).positionMs;
    case MediaDurationRole: return m_media.value(input.id).durationMs;
    case MediaStateRole: return m_media.value(input.id).state;
    case FrameRole: return frameUrl(m_frames.value(input.id));
    case PluginStatusRole: return m_pluginStatus.value(input.id);
    case MissingFilesRole: return m_missingFiles.value(input.id);
    case SignalRole: return m_signals.value(input.id);
    case AudioRole: return input.audio.toMap();
    case MinimizedRole: return input.minimized;
    default: return {};
    }
}

QHash<int, QByteArray> InputModel::roleNames() const
{
    return {
        {InputIdRole, "inputId"},
        {NumberRole, "number"},
        {NameRole, "name"},
        {KindRole, "kind"},
        {DetailRole, "detail"},
        {SlideTitleRole, "slideTitle"},
        {SlideTextRole, "slideText"},
        {SlideLayoutRole, "slideLayout"},
        {GroupsRole, "groups"},
        {MutedRole, "muted"},
        {MinimizedRole, "minimized"},
        {SettingsRole, "settings"},
        {SequenceIndexRole, "sequenceIndex"},
        {SequenceCountRole, "sequenceCount"},
        {MediaPositionRole, "mediaPosition"},
        {MediaDurationRole, "mediaDuration"},
        {MediaStateRole, "mediaState"},
        {FrameRole, "frame"},
        {PluginStatusRole, "pluginStatus"},
        {MissingFilesRole, "missingFiles"},
        {SignalRole, "signalState"},
        {AudioRole, "audio"},
    };
}

void InputModel::setInputs(QList<Input> inputs)
{
    const bool countChanges = inputs.size() != m_inputs.size();
    beginResetModel();
    m_sequences.clear();
    m_media.clear();
    m_frames.clear();
    m_pluginStatus.clear();
    m_signals.clear();
    m_missingFiles.clear();
    m_inputs = std::move(inputs);
    for (const Input &input : std::as_const(m_inputs))
        checkFiles(input);
    endResetModel();
    if (countChanges)
        emit countChanged();
}

void InputModel::append(const Input &input)
{
    const int row = count();
    beginInsertRows({}, row, row);
    m_inputs.append(input);
    checkFiles(input);
    endInsertRows();
    emit countChanged();
}

bool InputModel::replace(const Input &input)
{
    const int row = rowOf(input.id);
    if (row < 0)
        return false;
    m_inputs[row] = input;
    checkFiles(input);
    const QModelIndex changed = index(row);
    emit dataChanged(changed, changed);
    return true;
}

bool InputModel::setAudio(InputId id, const InputAudio &audio)
{
    const int row = rowOf(id);
    if (row < 0)
        return false;
    if (m_inputs.at(row).audio == audio)
        return true;
    m_inputs[row].audio = audio;
    const QModelIndex changed = index(row);
    emit dataChanged(changed, changed, {AudioRole});
    return true;
}

bool InputModel::remove(InputId id)
{
    const int row = rowOf(id);
    if (row < 0)
        return false;
    beginRemoveRows({}, row, row);
    m_sequences.remove(id);
    m_media.remove(id);
    m_frames.remove(id);
    m_pluginStatus.remove(id);
    m_signals.remove(id);
    m_missingFiles.remove(id);
    m_inputs.removeAt(row);
    endRemoveRows();
    // Os inputs depois do removido sobem uma posição: o número da grade muda.
    if (row < count())
        emit dataChanged(index(row), index(count() - 1), {NumberRole});
    emit countChanged();
    return true;
}

void InputModel::setSequencePosition(InputId id, int index, int count)
{
    const int row = rowOf(id);
    if (row < 0 || m_sequences.value(id) == qMakePair(index, count))
        return;
    m_sequences.insert(id, {index, count});
    const QModelIndex changed = this->index(row);
    emit dataChanged(changed, changed, {SequenceIndexRole, SequenceCountRole});
}

void InputModel::setMediaStatus(InputId id, int positionMs, int durationMs, int state)
{
    const int row = rowOf(id);
    const MediaStatus status{positionMs, durationMs, state};
    if (row < 0 || m_media.value(id) == status)
        return;
    m_media.insert(id, status);
    const QModelIndex changed = index(row);
    emit dataChanged(changed, changed, {MediaPositionRole, MediaDurationRole, MediaStateRole});
}

bool InputModel::move(InputId id, int toRow)
{
    const int from = rowOf(id);
    if (from < 0 || toRow < 0 || toRow >= count() || from == toRow)
        return false;
    beginMoveRows({}, from, from, {}, toRow > from ? toRow + 1 : toRow);
    m_inputs.move(from, toRow);
    endMoveRows();
    // Os números da grade (posição) mudam entre as duas linhas.
    emit dataChanged(index(std::min(from, toRow)), index(std::max(from, toRow)), {NumberRole});
    return true;
}

InputId InputModel::nextId() const
{
    InputId highest = 0;
    for (const Input &input : m_inputs)
        highest = std::max(highest, input.id);
    return highest + 1;
}

int InputModel::countOfKind(InputKind::Value kind) const
{
    return int(std::count_if(m_inputs.cbegin(), m_inputs.cend(),
                             [kind](const Input &input) { return input.kind == kind; }));
}

InputId InputModel::firstOfKind(InputKind::Value kind) const
{
    const auto found = std::find_if(m_inputs.cbegin(), m_inputs.cend(),
                                    [kind](const Input &input) { return input.kind == kind; });
    return found != m_inputs.cend() ? found->id : NoInput;
}

const Input *InputModel::find(InputId id) const
{
    const int row = rowOf(id);
    return row >= 0 ? &m_inputs.at(row) : nullptr;
}

int InputModel::rowOf(InputId id) const
{
    if (id == NoInput)
        return -1;
    for (int row = 0; row < m_inputs.size(); ++row) {
        if (m_inputs.at(row).id == id)
            return row;
    }
    return -1;
}

int InputModel::countInGroup(const QString &groupKey) const
{
    return int(std::count_if(m_inputs.cbegin(), m_inputs.cend(),
                             [&groupKey](const Input &input) { return input.groups.contains(groupKey); }));
}

void InputModel::setFrame(InputId id, const QString &imageFile)
{
    const int row = rowOf(id);
    if (row < 0 || m_frames.value(id) == imageFile)
        return;
    m_frames.insert(id, imageFile);
    const QModelIndex changed = index(row);
    emit dataChanged(changed, changed, {FrameRole});
}

void InputModel::setPluginStatus(InputId id, const QString &status)
{
    const int row = rowOf(id);
    if (row < 0 || m_pluginStatus.value(id) == status)
        return;
    m_pluginStatus.insert(id, status);
    const QModelIndex changed = index(row);
    emit dataChanged(changed, changed, {PluginStatusRole});
}

void InputModel::setSignal(InputId id, int signal)
{
    const int row = rowOf(id);
    if (row < 0 || m_signals.value(id) == signal)
        return;
    m_signals.insert(id, signal);
    const QModelIndex changed = index(row);
    emit dataChanged(changed, changed, {SignalRole});
}

void InputModel::checkFiles(const Input &input)
{
    const int missing = MissingMedia::countIn(input);
    if (missing > 0)
        m_missingFiles.insert(input.id, missing);
    else
        m_missingFiles.remove(input.id);
}

QVariantMap InputModel::get(int inputId) const
{
    const int row = rowOf(inputId);
    if (row < 0)
        return {};

    const QModelIndex idx = index(row);
    QVariantMap result;
    const QHash<int, QByteArray> roles = roleNames();
    for (auto it = roles.cbegin(); it != roles.cend(); ++it)
        result.insert(QString::fromLatin1(it.value()), data(idx, it.key()));
    return result;
}

QString InputModel::label(int inputId) const
{
    const int row = rowOf(inputId);
    if (row < 0)
        return {}; // o QML mostra "Nenhum input" (traduzido lá, atualiza ao trocar o idioma)
    return QStringLiteral("%1 · %2").arg(row + 1).arg(m_inputs.at(row).name);
}

void InputModel::toggleMute(int inputId)
{
    const int row = rowOf(inputId);
    if (row < 0)
        return;

    m_inputs[row].muted = !m_inputs[row].muted;
    const QModelIndex changed = index(row);
    emit dataChanged(changed, changed, {MutedRole});
}

bool InputModel::setMinimized(InputId id, bool minimized)
{
    const int row = rowOf(id);
    if (row < 0 || m_inputs[row].minimized == minimized)
        return false;
    m_inputs[row].minimized = minimized;
    const QModelIndex changed = index(row);
    emit dataChanged(changed, changed, {MinimizedRole});
    return true;
}

bool InputModel::setSetting(InputId id, const QString &key, const QVariant &value)
{
    const int row = rowOf(id);
    if (row < 0)
        return false;
    m_inputs[row].settings.insert(key, value);
    const QModelIndex changed = index(row);
    emit dataChanged(changed, changed, {SettingsRole});
    return true;
}

} // namespace fourclip
