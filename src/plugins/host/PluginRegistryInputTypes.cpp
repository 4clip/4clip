#include "PluginRegistry.h"

#include "InputModel.h"
#include "PluginInput.h"

#include <algorithm>

// PluginRegistry: o que o QML lê dos tipos de input dos plugins ativos ("Adicionar input",
// formulários, cartão e aba de um input de plugin, janelas próprias).

namespace fourclip {

namespace {

QVariantList actionsOf(const PluginContext &context, const QStringList &ids)
{
    QVariantList result;
    for (const QString &id : ids) {
        const auto it = std::find_if(context.actions().cbegin(), context.actions().cend(),
                                     [&](const plugin::Action &action) { return action.id == id; });
        if (it != context.actions().cend())
            result.append(QVariantMap{{QStringLiteral("id"), it->id},
                                      {QStringLiteral("label"), it->label},
                                      {QStringLiteral("icon"), it->icon}});
    }
    return result;
}

} // namespace

QVariantList PluginRegistry::inputTypes() const
{
    QVariantList result;
    for (const Entry &entry : m_entries) {
        if (!entry.active)
            continue;
        for (const plugin::InputType &type : entry.context->inputTypes()) {
            result.append(QVariantMap{{QStringLiteral("plugin"), entry.manifest.id},
                                      {QStringLiteral("pluginName"), entry.manifest.name},
                                      {QStringLiteral("typeId"), type.typeId},
                                      {QStringLiteral("name"), type.name},
                                      {QStringLiteral("category"), type.category},
                                      {QStringLiteral("hint"), type.hint},
                                      {QStringLiteral("formQml"), type.formQml},
                                      {QStringLiteral("draftControlsQml"), type.draftControlsQml}});
        }
    }
    return result;
}

QVariantMap PluginRegistry::inputType(const QString &pluginId, const QString &typeId) const
{
    for (const QVariant &type : inputTypes()) {
        const QVariantMap map = type.toMap();
        if (map.value(QStringLiteral("plugin")).toString() == pluginId && map.value(QStringLiteral("typeId")).toString() == typeId)
            return map;
    }
    return {};
}

QVariantList PluginRegistry::windows() const
{
    QVariantList result;
    for (const Entry &entry : m_entries) {
        if (entry.active && !entry.context->window().isEmpty())
            result.append(QVariantMap{{QStringLiteral("plugin"), entry.manifest.id},
                                      {QStringLiteral("url"), entry.context->window()}});
    }
    return result;
}

QVariantMap PluginRegistry::inputInfo(int inputId) const
{
    const Input *input = m_services.inputs->find(inputId);
    if (!input || input->kind != InputKind::Plugin)
        return {};
    QVariantMap info{{QStringLiteral("plugin"), PluginInput::pluginOf(*input)},
                     {QStringLiteral("typeId"), PluginInput::typeOf(*input)},
                     {QStringLiteral("active"), false}};
    const Entry *entry = ownerOf(inputId);
    const plugin::InputType *type = entry ? entry->context->typeOf(inputId) : nullptr;
    if (!type)
        return info;
    info.insert(QStringLiteral("active"), true);
    info.insert(QStringLiteral("pluginName"), entry->manifest.name);
    info.insert(QStringLiteral("name"), type->name);
    info.insert(QStringLiteral("tabQml"), type->tabQml);
    info.insert(QStringLiteral("cardActions"), actionsOf(*entry->context, type->cardActions));
    info.insert(QStringLiteral("rundownCues"), type->rundownCuesQuery);
    return info;
}

QVariantMap PluginRegistry::newDraft(const QString &pluginId, const QString &typeId) const
{
    int sequence = 1;
    for (const Input &input : m_services.inputs->inputs()) {
        if (PluginInput::isPlugin(input, pluginId) && PluginInput::typeOf(input) == typeId)
            ++sequence;
    }
    const Entry *entry = find(pluginId);
    if (!entry || !entry->active)
        return {};
    const auto &types = entry->context->inputTypes();
    const auto type = std::find_if(types.cbegin(), types.cend(),
                                   [&](const plugin::InputType &candidate) { return candidate.typeId == typeId; });
    if (type == types.cend())
        return {};
    return {{QStringLiteral("kind"), int(InputKind::Plugin)},
            {QStringLiteral("name"), QStringLiteral("%1 %2").arg(type->name).arg(sequence)},
            {QStringLiteral("settings"), PluginInput::settingsFor(pluginId, typeId)},
            {QStringLiteral("sourceLabel"), QStringLiteral("%1 · %2").arg(type->name, entry->manifest.name)}};
}

} // namespace fourclip
