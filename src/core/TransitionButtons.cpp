#include "TransitionButtons.h"

#include <algorithm>

namespace fourclip {
namespace TransitionButtonList {

namespace {

constexpr int DefaultFadeMs = 500;
constexpr int DefaultMergeMs = 1000;
constexpr int DefaultWipeMs = 800;
constexpr int DefaultStingerMs = 1200;

bool isValidIndex(qsizetype index)
{
    return index >= 0 && index < TransitionButtonCount;
}

} // namespace

TransitionButtons defaults()
{
    return {
        TransitionSpec::of(TransitionKind::Fade, DefaultFadeMs),
        TransitionSpec::of(TransitionKind::Merge, DefaultMergeMs),
        TransitionSpec::of(TransitionKind::Wipe, DefaultWipeMs),
        TransitionSpec::of(TransitionKind::Stinger, DefaultStingerMs),
    };
}

QStringList names(const TransitionButtons &buttons)
{
    QStringList result;
    for (const TransitionSpec &button : buttons) {
        const QString name = Transitions::kindName(button.kind);
        const auto sameKind = [&button](const TransitionSpec &other) { return other.kind == button.kind; };
        if (std::count_if(buttons.cbegin(), buttons.cend(), sameKind) < 2) {
            result.append(name);
            continue;
        }
        const auto here = buttons.cbegin() + result.size();
        const auto ordinal = std::count_if(buttons.cbegin(), here, sameKind) + 1;
        result.append(QStringLiteral("%1 %2").arg(name).arg(ordinal));
    }
    return result;
}

std::optional<int> indexNamed(const TransitionButtons &buttons, const QString &name)
{
    const QString wanted = name.trimmed();
    const qsizetype exact = names(buttons).indexOf(wanted, 0, Qt::CaseInsensitive);
    if (isValidIndex(exact))
        return int(exact);
    const auto kind = Transitions::kindFromName(wanted);
    return kind ? indexOfKind(buttons, *kind, 1) : std::nullopt;
}

std::optional<int> indexOfKind(const TransitionButtons &buttons, TransitionKind kind, int ordinal)
{
    int seen = 0;
    for (int index = 0; index < TransitionButtonCount; ++index) {
        if (buttons[std::size_t(index)].kind == kind && ++seen == ordinal)
            return index;
    }
    return std::nullopt;
}

QVariantList toList(const TransitionButtons &buttons)
{
    QVariantList list;
    for (const TransitionSpec &button : buttons)
        list.append(button.toMap());
    return list;
}

TransitionButtons fromList(const QVariantList &list)
{
    TransitionButtons buttons = defaults();
    for (int index = 0; index < TransitionButtonCount && index < list.size(); ++index) {
        const QVariantMap map = list.at(index).toMap();
        if (Transitions::kindFromName(map.value(QStringLiteral("kind")).toString()))
            buttons[std::size_t(index)] = TransitionSpec::fromMap(map);
    }
    return buttons;
}

} // namespace TransitionButtonList
} // namespace fourclip
