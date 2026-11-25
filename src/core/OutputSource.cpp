#include "OutputSource.h"

namespace fourclip {

namespace {

const QString InputPrefix = QStringLiteral("input:");

struct NamedKind
{
    OutputSource::Kind kind;
    QLatin1String key;
};

constexpr NamedKind NamedKinds[] = {
    {OutputSource::Kind::Program, QLatin1String("program")},
    {OutputSource::Kind::Preview, QLatin1String("preview")},
    {OutputSource::Kind::Multiview, QLatin1String("multiview")},
    {OutputSource::Kind::None, QLatin1String("none")},
};

} // namespace

QString OutputSource::key() const
{
    if (kind == Kind::Input)
        return InputPrefix + QString::number(input);
    for (const NamedKind &named : NamedKinds) {
        if (named.kind == kind)
            return named.key;
    }
    return QStringLiteral("none");
}

OutputSource OutputSource::fromKey(const QString &key, bool *ok)
{
    if (ok)
        *ok = true;
    for (const NamedKind &named : NamedKinds) {
        if (key == named.key)
            return {named.kind, NoInput};
    }
    bool isNumber = false;
    const InputId id = key.startsWith(InputPrefix) ? key.mid(InputPrefix.size()).toInt(&isNumber) : NoInput;
    if (isNumber && id >= 0)
        return ofInput(id);
    if (ok)
        *ok = false;
    return none();
}

} // namespace fourclip
