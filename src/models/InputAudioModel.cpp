#include "InputAudioModel.h"

#include "InputModel.h"

#include <algorithm>

namespace fourclip {

namespace {

const QList<int> InputRoles{InputAudioModel::NumberRole, InputAudioModel::NameRole, InputAudioModel::KindRole,
                            InputAudioModel::VolumeDbRole, InputAudioModel::MutedRole,
                            InputAudioModel::AudioModeRole};

} // namespace

InputAudioModel::InputAudioModel(const InputModel *inputs, QObject *parent)
    : QAbstractListModel(parent)
    , m_inputs(inputs)
{
    Q_ASSERT(inputs);
    connect(inputs, &QAbstractItemModel::modelReset, this, &InputAudioModel::rebuild);
    connect(inputs, &QAbstractItemModel::rowsInserted, this, &InputAudioModel::rebuild);
    connect(inputs, &QAbstractItemModel::rowsRemoved, this, &InputAudioModel::rebuild);
    connect(inputs, &QAbstractItemModel::rowsMoved, this, &InputAudioModel::rebuild);
    connect(inputs, &QAbstractItemModel::dataChanged, this, &InputAudioModel::forwardChange);
    rebuild();
}

int InputAudioModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_rows.size());
}

QVariant InputAudioModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return {};
    const Row &row = m_rows.at(index.row());
    return InputRoles.contains(role) || role == Qt::DisplayRole ? inputData(row, role) : liveData(row, role);
}

QVariant InputAudioModel::inputData(const Row &row, int role) const
{
    const Input *input = m_inputs ? m_inputs->find(row.id) : nullptr;
    if (!input)
        return {};
    switch (role) {
    case NumberRole: return m_inputs->rowOf(row.id) + 1;
    case Qt::DisplayRole:
    case NameRole: return input->name;
    case KindRole: return int(input->kind);
    case VolumeDbRole: return input->audio.volumeDb;
    case MutedRole: return input->muted;
    case AudioModeRole: return int(input->audio.mode);
    default: return {};
    }
}

QVariant InputAudioModel::liveData(const Row &row, int role) const
{
    switch (role) {
    case InputIdRole: return row.id;
    case SoundStateRole: return int(row.live.state);
    case OffScreenRole: return row.live.offScreen;
    case InProgramRole: return row.live.inProgram;
    case InPreviewRole: return row.live.inPreview;
    case LevelLeftRole: return row.live.level.leftDb;
    case LevelRightRole: return row.live.level.rightDb;
    default: return {};
    }
}

QHash<int, QByteArray> InputAudioModel::roleNames() const
{
    return {
        {InputIdRole, "inputId"},     {NumberRole, "number"},         {NameRole, "name"},
        {KindRole, "kind"},           {VolumeDbRole, "volumeDb"},     {MutedRole, "muted"},
        {AudioModeRole, "audioMode"}, {SoundStateRole, "soundState"}, {OffScreenRole, "offScreen"},
        {InProgramRole, "inProgram"}, {InPreviewRole, "inPreview"},   {LevelLeftRole, "levelLeft"},
        {LevelRightRole, "levelRight"},
    };
}

QList<InputId> InputAudioModel::ids() const
{
    QList<InputId> ids;
    for (const Row &row : m_rows)
        ids.append(row.id);
    return ids;
}

int InputAudioModel::rowOf(InputId id) const
{
    for (int row = 0; row < m_rows.size(); ++row) {
        if (m_rows.at(row).id == id)
            return row;
    }
    return -1;
}

void InputAudioModel::setLive(InputId id, const Live &live)
{
    const int row = rowOf(id);
    if (row < 0 || m_rows.at(row).live == live)
        return;
    const QList<int> roles = changedRoles(m_rows.at(row).live, live);
    m_rows[row].live = live;
    emit dataChanged(index(row), index(row), roles);
}

QList<int> InputAudioModel::changedRoles(const Live &before, const Live &after)
{
    QList<int> roles;
    if (before.state != after.state)
        roles.append(SoundStateRole);
    if (before.offScreen != after.offScreen)
        roles.append(OffScreenRole);
    if (before.inProgram != after.inProgram)
        roles.append(InProgramRole);
    if (before.inPreview != after.inPreview)
        roles.append(InPreviewRole);
    if (!(before.level == after.level))
        roles.append({LevelLeftRole, LevelRightRole});
    return roles;
}

// Estrutura mudou (input novo, apagado, movido, projeto aberto): as faixas são refeitas. O
// estado de cada uma volta no próximo cálculo do InputAudioState.
void InputAudioModel::rebuild()
{
    beginResetModel();
    QList<Row> rows;
    for (const Input &input : m_inputs->inputs()) {
        if (InputKind::hasAudio(input.kind)) {
            const int old = rowOf(input.id);
            rows.append({input.id, old >= 0 ? m_rows.at(old).live : Live()});
        }
    }
    m_rows = rows;
    endResetModel();
}

void InputAudioModel::forwardChange(const QModelIndex &topLeft, const QModelIndex &bottomRight,
                                    const QList<int> &roles)
{
    // Tipo trocado (Propriedades) pode tirar ou dar som ao input: refaz as faixas.
    if (roles.isEmpty() || roles.contains(InputModel::KindRole)) {
        const QList<InputId> before = ids();
        QList<InputId> after;
        for (const Input &input : m_inputs->inputs()) {
            if (InputKind::hasAudio(input.kind))
                after.append(input.id);
        }
        if (before != after)
            return rebuild();
    }
    // Posição da mídia, quadros e sinal mudam o tempo todo e não aparecem na faixa.
    static const QList<int> watched{InputModel::NameRole, InputModel::MutedRole, InputModel::AudioRole,
                                    InputModel::KindRole};
    if (!roles.isEmpty() && std::none_of(roles.cbegin(), roles.cend(), [](int r) { return watched.contains(r); }))
        return;
    for (int inputRow = topLeft.row(); inputRow <= bottomRight.row(); ++inputRow) {
        const int row = rowOf(m_inputs->inputs().at(inputRow).id);
        if (row >= 0)
            emit dataChanged(index(row), index(row), InputRoles);
    }
}

} // namespace fourclip
