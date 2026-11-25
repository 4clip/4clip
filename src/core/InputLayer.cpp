#include "InputLayer.h"

namespace fourclip {

QVariantList InputLayer::toList(const QList<InputLayer> &layers)
{
    QVariantList list;
    for (const InputLayer &layer : layers) {
        list.append(QVariantMap{
            {QStringLiteral("input"), layer.input},
            {QStringLiteral("placement"), layer.placement.toMap()},
        });
    }
    return list;
}

QList<InputLayer> InputLayer::fromList(const QVariantList &list)
{
    QList<InputLayer> layers;
    for (const QVariant &value : list) {
        const QVariantMap map = value.toMap();
        layers.append({map.value(QStringLiteral("input"), NoInput).toInt(),
                       Placement::fromMap(map.value(QStringLiteral("placement")).toMap())});
    }
    return layers;
}

} // namespace fourclip
