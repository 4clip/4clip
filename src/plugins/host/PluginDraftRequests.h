#pragma once

#include "PluginContext.h"
#include "PluginDrafts.h"
#include "FourclipPlugin.h"

#include <functional>

namespace fourclip {

// O pedido de prévia do "Adicionar input" que está com um plugin (FourclipPlugin::showDraft) e os
// quadros que ele devolve (PluginHost::setDraftFrame). Um pedido por vez, com id novo a cada
// rascunho: quadro de pedido antigo ou de outro plugin é ignorado. Criado pelo PluginRegistry.
class PluginDraftRequests final : public PluginDrafts
{
public:
    struct Target
    {
        plugin::FourclipPlugin *plugin = nullptr;
        const PluginContext *context = nullptr;
    };
    // O plugin ativo com esse id, ou Target vazio.
    using Lookup = std::function<Target(const QString &pluginId)>;

    explicit PluginDraftRequests(Lookup lookup);

    bool drawsDraft(const Input &draft) const override;
    bool showDraft(const Input &draft, Listener listener) override;
    void clearDraft() override;

    // Vindo do PluginContext do plugin `pluginId`.
    void deliver(const QString &pluginId, int draftId, const QString &imageFile);
    // O plugin vai sair (desativado, retirado): o pedido dele acaba e ele para de desenhar.
    // Devolve o aviso a quem pediu (Listener::ended), para chamar depois que o plugin saiu de vez
    // (o pedinte reavalia e já não o acha ativo). Vazio se o pedido não era desse plugin.
    [[nodiscard]] std::function<void()> forgetPlugin(const QString &pluginId);

private:
    const plugin::InputType *typeOf(const Input &draft, const Target &target) const;
    void reset();

    Lookup m_lookup;
    QString m_pluginId; // dono do pedido atual (vazio: nenhum)
    int m_draftId = 0;
    int m_lastId = 0;
    Listener m_listener;
};

} // namespace fourclip
