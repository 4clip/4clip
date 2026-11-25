#include "DisplayStyle.h"

#include <QHash>

namespace fourclip::biblia {

namespace {

using Model = DisplayStyle::Model;
using ReferencePlace = DisplayStyle::ReferencePlace;

const QString ModelKey = QStringLiteral("model");
const QString ReferenceKey = QStringLiteral("reference");
const QString SplitKey = QStringLiteral("split");
const QString OneVerseKey = QStringLiteral("oneVerse");
const QString ShowVersionKey = QStringLiteral("showVersion");

const QHash<QString, Model> &modelNames()
{
    static const QHash<QString, Model> Names{
        {QStringLiteral("full"), Model::Fullscreen},
        {QStringLiteral("lower"), Model::LowerThird},
        {QStringLiteral("camera"), Model::OverCamera},
    };
    return Names;
}

const QHash<QString, ReferencePlace> &placeNames()
{
    static const QHash<QString, ReferencePlace> Names{
        {QStringLiteral("top"), ReferencePlace::Top},
        {QStringLiteral("bottom"), ReferencePlace::Bottom},
    };
    return Names;
}

bool boolOr(const QVariantMap &map, const QString &key, bool fallback)
{
    const QVariant value = map.value(key);
    return value.typeId() == QMetaType::Bool ? value.toBool() : fallback;
}

} // namespace

QVariantMap DisplayStyle::toMap() const
{
    return {
        {ModelKey, modelNames().key(model)},
        {ReferenceKey, placeNames().key(reference)},
        {SplitKey, split},
        {OneVerseKey, oneVerse},
        {ShowVersionKey, showVersion},
    };
}

DisplayStyle DisplayStyle::fromMap(const QVariantMap &map)
{
    const DisplayStyle defaults;
    DisplayStyle style;
    style.model = modelNames().value(map.value(ModelKey).toString(), defaults.model);
    style.reference = placeNames().value(map.value(ReferenceKey).toString(), defaults.reference);
    style.split = boolOr(map, SplitKey, defaults.split);
    style.oneVerse = boolOr(map, OneVerseKey, defaults.oneVerse);
    style.showVersion = boolOr(map, ShowVersionKey, defaults.showVersion);
    return style;
}

} // namespace fourclip::biblia
