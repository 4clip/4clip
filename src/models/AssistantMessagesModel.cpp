#include "AssistantMessagesModel.h"

#include <algorithm>

namespace fourclip {

AssistantMessagesModel::AssistantMessagesModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int AssistantMessagesModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant AssistantMessagesModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return {};
    const AssistantMessage &message = m_messages.at(index.row());
    switch (role) {
    case MessageIdRole: return message.id;
    case KindRole: return kindKey(message.kind);
    case TextRole: return message.text;
    case DetailRole: return message.detail;
    case StateRole: return stateKey(message.state);
    case DangerRole: return message.danger;
    case OptionsRole: return message.options;
    case ChosenRole: return message.chosen;
    default: return {};
    }
}

QHash<int, QByteArray> AssistantMessagesModel::roleNames() const
{
    return {
        {MessageIdRole, "messageId"}, {KindRole, "kind"},     {TextRole, "text"},       {DetailRole, "detail"},
        {StateRole, "status"},         {DangerRole, "danger"}, {OptionsRole, "options"}, {ChosenRole, "chosen"},
    };
}

int AssistantMessagesModel::append(AssistantMessage message)
{
    message.id = m_nextId++;
    const int row = count();
    beginInsertRows({}, row, row);
    m_messages.append(message);
    endInsertRows();
    emit countChanged();
    return message.id;
}

const AssistantMessage *AssistantMessagesModel::find(int id) const
{
    const int row = rowOf(id);
    return row < 0 ? nullptr : &m_messages.at(row);
}

bool AssistantMessagesModel::resolve(int id, AssistantMessage::State state, const QString &detail, const QString &chosen)
{
    const int row = rowOf(id);
    if (row < 0)
        return false;
    AssistantMessage &message = m_messages[row];
    QList<int> roles;
    if (message.state != state) {
        message.state = state;
        roles.append(StateRole);
    }
    if (message.detail != detail) {
        message.detail = detail;
        roles.append(DetailRole);
    }
    if (message.chosen != chosen) {
        message.chosen = chosen;
        roles.append(ChosenRole);
    }
    if (!roles.isEmpty())
        emit dataChanged(index(row), index(row), roles);
    return true;
}

void AssistantMessagesModel::clear()
{
    if (m_messages.isEmpty())
        return;
    beginResetModel();
    m_messages.clear();
    endResetModel();
    emit countChanged();
}

QString AssistantMessagesModel::kindKey(AssistantMessage::Kind kind)
{
    switch (kind) {
    case AssistantMessage::Kind::User: return QStringLiteral("user");
    case AssistantMessage::Kind::Assistant: return QStringLiteral("assistant");
    case AssistantMessage::Kind::Action: return QStringLiteral("action");
    case AssistantMessage::Kind::Confirm: return QStringLiteral("confirm");
    case AssistantMessage::Kind::Choice: return QStringLiteral("choice");
    case AssistantMessage::Kind::Notice: return QStringLiteral("notice");
    }
    return {};
}

QString AssistantMessagesModel::stateKey(AssistantMessage::State state)
{
    switch (state) {
    case AssistantMessage::State::None: return {};
    case AssistantMessage::State::Pending: return QStringLiteral("pending");
    case AssistantMessage::State::Done: return QStringLiteral("done");
    case AssistantMessage::State::Cancelled: return QStringLiteral("cancelled");
    case AssistantMessage::State::Failed: return QStringLiteral("failed");
    }
    return {};
}

int AssistantMessagesModel::rowOf(int id) const
{
    const auto found = std::find_if(m_messages.cbegin(), m_messages.cend(),
                                    [id](const AssistantMessage &message) { return message.id == id; });
    return found == m_messages.cend() ? -1 : int(found - m_messages.cbegin());
}

} // namespace fourclip
