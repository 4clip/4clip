#include "GroupsController.h"

#include "GroupModel.h"
#include "InputModel.h"
#include "Logging.h"

#include <QSet>

#include <algorithm>
#include <array>

namespace fourclip {

namespace {

struct Swatch
{
    const char *name;
    QColor color;
};

// Cores do mockup (TabsManage): fortes o bastante para o pontinho aparecer no escuro.
const std::array<Swatch, 6> Palette{{
    {QT_TRANSLATE_NOOP("GroupsController", "Azul"), QColor(0x25, 0x63, 0xEB)},
    {QT_TRANSLATE_NOOP("GroupsController", "Roxo"), QColor(0x7C, 0x3A, 0xED)},
    {QT_TRANSLATE_NOOP("GroupsController", "Verde"), QColor(0x0F, 0x76, 0x6E)},
    {QT_TRANSLATE_NOOP("GroupsController", "Laranja"), QColor(0xB4, 0x53, 0x09)},
    {QT_TRANSLATE_NOOP("GroupsController", "Vermelho"), QColor(0xB9, 0x1C, 0x1C)},
    {QT_TRANSLATE_NOOP("GroupsController", "Rosa"), QColor(0xBE, 0x18, 0x5D)},
}};

const QString KeyPrefix = QStringLiteral("aba-");

} // namespace

GroupsController::GroupsController(GroupModel *groups, InputModel *inputs, QObject *parent)
    : QObject(parent)
    , m_groups(groups)
    , m_inputs(inputs)
{
    Q_ASSERT(groups && inputs);
}

QVariantList GroupsController::palette() const
{
    QVariantList list;
    for (const Swatch &swatch : Palette)
        list.append(QVariantMap{{QStringLiteral("name"), tr(swatch.name)}, {QStringLiteral("color"), swatch.color}});
    return list;
}

QString GroupsController::create()
{
    const Group group{uniqueKey(), uniqueLabel(), nextColor()};
    m_groups->append(group);
    qCInfo(lcSwitcher) << "Aba criada:" << group.key;
    return group.key;
}

bool GroupsController::rename(const QString &key, const QString &label)
{
    const Group *current = m_groups->find(key);
    const QString trimmed = label.simplified();
    if (!current || trimmed.isEmpty())
        return false;
    if (current->label == trimmed)
        return true;
    Group group = *current;
    group.label = trimmed;
    return m_groups->update(group);
}

bool GroupsController::setColor(const QString &key, const QColor &color)
{
    const Group *current = m_groups->find(key);
    if (!current || !color.isValid())
        return false;
    if (current->color == color)
        return true;
    Group group = *current;
    group.color = color;
    return m_groups->update(group);
}

bool GroupsController::move(const QString &key, int delta)
{
    const int row = m_groups->rowOf(key);
    return row >= 0 && m_groups->move(row, row + delta);
}

bool GroupsController::remove(const QString &key)
{
    if (!m_groups->find(key))
        return false;
    for (Input input : m_inputs->inputs()) {
        if (input.groups.removeAll(key) > 0)
            m_inputs->replace(input);
    }
    m_groups->remove(key);
    emit removed(key);
    emit membershipChanged();
    return true;
}

bool GroupsController::setMember(const QString &key, int inputId, bool member)
{
    const Input *current = m_inputs->find(inputId);
    if (!current || !m_groups->find(key) || current->groups.contains(key) == member)
        return false;
    Input input = *current;
    if (member)
        input.groups.append(key);
    else
        input.groups.removeAll(key);
    m_inputs->replace(input);
    emit membershipChanged();
    return true;
}

bool GroupsController::isMember(const QString &key, int inputId) const
{
    const Input *input = m_inputs->find(inputId);
    return input && input->groups.contains(key);
}

QVariantList GroupsController::colorsOf(int inputId) const
{
    QVariantList colors;
    const Input *input = m_inputs->find(inputId);
    if (!input)
        return colors;
    for (const Group &group : m_groups->groups()) {
        if (input->groups.contains(group.key))
            colors.append(group.color);
    }
    return colors;
}

// Chave livre: nem aba atual nem chave que algum input ainda tenha (de uma aba apagada fora
// daqui, ou de um preset antigo). Reaproveitar uma dessas poria inputs numa aba nova sem querer.
QString GroupsController::uniqueKey() const
{
    QSet<QString> used;
    for (const Group &group : m_groups->groups())
        used.insert(group.key);
    for (const Input &input : m_inputs->inputs()) {
        for (const QString &key : input.groups)
            used.insert(key);
    }
    for (int n = 1;; ++n) {
        const QString key = KeyPrefix + QString::number(n);
        if (!used.contains(key))
            return key;
    }
}

QString GroupsController::uniqueLabel() const
{
    const QString base = tr("Nova aba");
    QString label = base;
    for (int n = 2;; ++n) {
        const auto &groups = m_groups->groups();
        const bool taken = std::any_of(groups.cbegin(), groups.cend(),
                                       [&label](const Group &group) { return group.label == label; });
        if (!taken)
            return label;
        label = QStringLiteral("%1 %2").arg(base).arg(n);
    }
}

// A primeira cor da paleta que nenhuma aba usa; todas usadas, recomeça pela contagem.
QColor GroupsController::nextColor() const
{
    const auto &groups = m_groups->groups();
    for (const Swatch &swatch : Palette) {
        const bool used = std::any_of(groups.cbegin(), groups.cend(),
                                      [&swatch](const Group &group) { return group.color == swatch.color; });
        if (!used)
            return swatch.color;
    }
    return Palette.at(std::size_t(groups.size()) % Palette.size()).color;
}

} // namespace fourclip
