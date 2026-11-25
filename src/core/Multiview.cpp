#include "Multiview.h"

#include <QVariantList>

namespace fourclip {

namespace {

struct LayoutShape
{
    QLatin1String key;
    int cellCount;
    int gridSize;
};

// Índice = MultiviewSettings::Layout.
constexpr LayoutShape Shapes[MultiviewSettings::LayoutCount] = {
    {QLatin1String("2x2"), 4, 2},
    {QLatin1String("3x3"), 9, 3},
    {QLatin1String("1+7"), 8, 4},
};

const LayoutShape &shapeOf(MultiviewSettings::Layout layout)
{
    return Shapes[int(layout)];
}

// 1+7: o quadro grande ocupa 3×3 no canto; três quadros à direita e quatro embaixo.
MultiviewCellRect onePlusSevenRect(int index)
{
    constexpr int BigSpan = 3;
    if (index == 0)
        return {0, 0, BigSpan, BigSpan};
    if (index <= BigSpan)
        return {BigSpan, index - 1, 1, 1};
    return {index - BigSpan - 1, BigSpan, 1, 1};
}

QVariantList keysOf(const QList<OutputSource> &sources)
{
    QVariantList keys;
    for (const OutputSource &source : sources)
        keys.append(source.key());
    return keys;
}

QList<OutputSource> sourcesOf(const QVariantList &keys)
{
    QList<OutputSource> sources;
    for (const QVariant &key : keys)
        sources.append(OutputSource::fromKey(key.toString()));
    return sources;
}

} // namespace

int MultiviewSettings::cellCount(Layout layout)
{
    return shapeOf(layout).cellCount;
}

int MultiviewSettings::gridSize(Layout layout)
{
    return shapeOf(layout).gridSize;
}

MultiviewCellRect MultiviewSettings::cellRect(Layout layout, int index)
{
    if (layout == Layout::OnePlusSeven)
        return onePlusSevenRect(index);
    const int size = gridSize(layout);
    return {index % size, index / size, 1, 1};
}

QList<OutputSource> MultiviewSettings::defaultCells(Layout layout, const QList<InputId> &inputs)
{
    QList<OutputSource> cells;
    if (layout == Layout::OnePlusSeven)
        cells = {OutputSource::program(), OutputSource::preview()};
    else
        cells = {OutputSource::preview(), OutputSource::program()};
    for (InputId input : inputs) {
        if (cells.size() >= cellCount(layout))
            break;
        cells.append(OutputSource::ofInput(input));
    }
    while (cells.size() < cellCount(layout))
        cells.append(OutputSource::none());
    return cells;
}

QList<OutputSource> MultiviewSettings::cellsOf(Layout which, const QList<InputId> &inputs) const
{
    QList<OutputSource> chosen = cells[int(which)];
    if (chosen.isEmpty())
        return defaultCells(which, inputs);
    chosen.resize(cellCount(which), OutputSource::none());
    return chosen;
}

QString MultiviewSettings::layoutKey(Layout layout)
{
    return shapeOf(layout).key;
}

bool MultiviewSettings::layoutFromKey(const QString &key, Layout *layout)
{
    for (int i = 0; i < LayoutCount; ++i) {
        if (key == Shapes[i].key) {
            *layout = Layout(i);
            return true;
        }
    }
    return false;
}

QVariantMap MultiviewSettings::toMap() const
{
    QVariantMap cellMap;
    for (int i = 0; i < LayoutCount; ++i) {
        if (!cells[i].isEmpty())
            cellMap.insert(Shapes[i].key, keysOf(cells[i]));
    }
    return {
        {QStringLiteral("layout"), layoutKey(layout)}, {QStringLiteral("cells"), cellMap},
        {QStringLiteral("clock"), clock},           {QStringLiteral("tally"), tally},
        {QStringLiteral("names"), names},           {QStringLiteral("meters"), meters},
    };
}

MultiviewSettings MultiviewSettings::fromMap(const QVariantMap &map)
{
    MultiviewSettings settings;
    layoutFromKey(map.value(QStringLiteral("layout")).toString(), &settings.layout);
    const QVariantMap cellMap = map.value(QStringLiteral("cells")).toMap();
    for (int i = 0; i < LayoutCount; ++i)
        settings.cells[i] = sourcesOf(cellMap.value(Shapes[i].key).toList());
    settings.clock = map.value(QStringLiteral("clock"), settings.clock).toBool();
    settings.tally = map.value(QStringLiteral("tally"), settings.tally).toBool();
    settings.names = map.value(QStringLiteral("names"), settings.names).toBool();
    settings.meters = map.value(QStringLiteral("meters"), settings.meters).toBool();
    return settings;
}

} // namespace fourclip
