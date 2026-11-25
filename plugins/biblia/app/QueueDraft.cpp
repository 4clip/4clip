#include "QueueDraft.h"

#include "Passage.h"

#include <algorithm>

namespace fourclip::biblia {

namespace {

const QString LabelKey = QStringLiteral("label");
const QString IdKey = QStringLiteral("id");

} // namespace

QVariantList QueueDraft::added(const QVariantList &pending, const QVariantMap &passage, const QString &label) const
{
    const Passage wanted = Passage::fromMap(passage);
    const bool repeated = std::any_of(pending.cbegin(), pending.cend(), [&wanted](const QVariant &item) {
        return Passage::fromMap(item.toMap()) == wanted;
    });
    if (!wanted.isValid() || repeated)
        return pending;
    QVariantMap entry = wanted.toMap(); // sem `verse`: a fila não guarda o versículo da prévia
    entry.insert(LabelKey, label);
    QVariantList result = pending;
    result.append(entry);
    return result;
}

QVariantList QueueDraft::removed(const QVariantList &pending, int index) const
{
    if (index < 0 || index >= pending.size())
        return pending;
    QVariantList result = pending;
    result.removeAt(index);
    return result;
}

QString QueueDraft::initialVersion(const QVariantList &installed, const QString &chosen) const
{
    const bool stillInstalled = std::any_of(installed.cbegin(), installed.cend(), [&chosen](const QVariant &version) {
        return version.toMap().value(IdKey).toString() == chosen;
    });
    if (!chosen.isEmpty() && stillInstalled)
        return chosen;
    return installed.isEmpty() ? QString() : installed.constFirst().toMap().value(IdKey).toString();
}

} // namespace fourclip::biblia
