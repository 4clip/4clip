#include "BridgeCodec.h"

namespace fourclip::plugin::bridge {

namespace {

const QString IdKey = QStringLiteral("id");
const QString NameKey = QStringLiteral("name");
const QString TypeIdKey = QStringLiteral("typeId");
const QString StateKey = QStringLiteral("state");
const QString LabelKey = QStringLiteral("label");
const QString IconKey = QStringLiteral("icon");
const QString CategoryKey = QStringLiteral("category");
const QString HintKey = QStringLiteral("hint");
const QString CardActionsKey = QStringLiteral("cardActions");
const QString NextActionKey = QStringLiteral("nextAction");
const QString PreviousActionKey = QStringLiteral("previousAction");
const QString FirstActionKey = QStringLiteral("firstAction");
const QString FormQmlKey = QStringLiteral("formQml");
const QString TabQmlKey = QStringLiteral("tabQml");
const QString UrlKey = QStringLiteral("url");
const QString WidthKey = QStringLiteral("width");
const QString HeightKey = QStringLiteral("height");
const QString TransparentKey = QStringLiteral("transparent");

} // namespace

QVariantMap toMap(const InputRef &input)
{
    return {{IdKey, input.id}, {NameKey, input.name}, {TypeIdKey, input.typeId}, {StateKey, input.state}};
}

InputRef inputFromMap(const QVariantMap &map)
{
    bool ok = false;
    const int id = map.value(IdKey).toInt(&ok);
    return {ok ? id : NoInput, map.value(NameKey).toString(), map.value(TypeIdKey).toString(),
            map.value(StateKey).toMap()};
}

QVariantList toList(const QList<InputRef> &inputs)
{
    QVariantList list;
    for (const InputRef &input : inputs)
        list.append(toMap(input));
    return list;
}

QList<InputRef> inputsFromList(const QVariantList &list)
{
    QList<InputRef> inputs;
    for (const QVariant &item : list)
        inputs.append(inputFromMap(item.toMap()));
    return inputs;
}

QVariantList toList(const QList<InputId> &ids)
{
    QVariantList list;
    for (InputId id : ids)
        list.append(id);
    return list;
}

QList<InputId> idsFromList(const QVariantList &list)
{
    QList<InputId> ids;
    for (const QVariant &item : list)
        ids.append(item.toInt());
    return ids;
}

QVariantMap toMap(const Action &action)
{
    return {{IdKey, action.id}, {LabelKey, action.label}, {IconKey, action.icon}};
}

Action actionFromMap(const QVariantMap &map)
{
    return {map.value(IdKey).toString(), map.value(LabelKey).toString(), map.value(IconKey).toString()};
}

// draftPreview, draftControlsQml e rundownCuesQuery não vão pela ponte: ficam vazios para os
// plugins instalados.
QVariantMap toMap(const InputType &type)
{
    return {{TypeIdKey, type.typeId},           {NameKey, type.name},
            {CategoryKey, type.category},       {HintKey, type.hint},
            {CardActionsKey, type.cardActions}, {NextActionKey, type.nextAction},
            {PreviousActionKey, type.previousAction}, {FirstActionKey, type.firstAction},
            {FormQmlKey, type.formQml.toString()},
            {TabQmlKey, type.tabQml.toString()}};
}

InputType inputTypeFromMap(const QVariantMap &map)
{
    InputType type;
    type.typeId = map.value(TypeIdKey).toString();
    type.name = map.value(NameKey).toString();
    type.category = map.value(CategoryKey).toString();
    type.hint = map.value(HintKey).toString();
    type.cardActions = map.value(CardActionsKey).toStringList();
    type.nextAction = map.value(NextActionKey).toString();
    type.previousAction = map.value(PreviousActionKey).toString();
    type.firstAction = map.value(FirstActionKey).toString();
    type.formQml = QUrl(map.value(FormQmlKey).toString());
    type.tabQml = QUrl(map.value(TabQmlKey).toString());
    return type;
}

QVariantMap toMap(const WebPage &page)
{
    return {{UrlKey, page.url.toString()},
            {WidthKey, page.size.width()},
            {HeightKey, page.size.height()},
            {TransparentKey, page.transparent}};
}

WebPage webPageFromMap(const QVariantMap &map)
{
    WebPage page;
    page.url = QUrl(map.value(UrlKey).toString());
    page.size = QSize(map.value(WidthKey, page.size.width()).toInt(), map.value(HeightKey, page.size.height()).toInt());
    page.transparent = map.value(TransparentKey, page.transparent).toBool();
    return page;
}

} // namespace fourclip::plugin::bridge
