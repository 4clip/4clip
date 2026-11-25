#include "PresetParts.h"

namespace fourclip {

QStringList PresetParts::names() const
{
    QStringList list;
    if (streaming)
        list.append(StreamingName);
    if (shortcuts)
        list.append(ShortcutsName);
    if (outputs)
        list.append(OutputsName);
    return list;
}

PresetParts PresetParts::fromNames(const QStringList &names)
{
    PresetParts parts;
    parts.streaming = names.contains(StreamingName);
    parts.shortcuts = names.contains(ShortcutsName);
    parts.outputs = names.contains(OutputsName);
    return parts;
}

} // namespace fourclip
