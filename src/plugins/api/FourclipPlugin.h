#pragma once

#include "PluginHost.h"

#include <QVariantMap>

#include <optional>

namespace fourclip::plugin {

// Um plugin do 4clip. Na versão 1 os plugins são compilados junto com o app
// (registerBuiltinPlugins) e ativados em Configurações › Plugins.
class FourclipPlugin
{
public:
    virtual ~FourclipPlugin() = default;

    virtual Manifest manifest() const = 0;
    // Registra tipos, ações e páginas. O host vale até deactivate().
    virtual void activate(PluginHost &host) = 0;
    virtual void deactivate() = 0;

    // Os inputs do plugin mudaram (adicionado, removido, renomeado, preset aberto).
    virtual void inputsChanged() {}
    // A resolução do projeto (PluginHost::frameSize) mudou: redesenhe quadros e páginas nela.
    // Acrescentado sem mudar ApiVersion: o padrão não faz nada.
    virtual void frameSizeChanged() {}
    // Ação registrada com registerAction. `input` = NoInput: o input do plugin no ar.
    // false: nada a fazer (input de outro tipo, fim da lista...).
    virtual bool runAction(const QString &actionId, InputId input) = 0;
    // A mesma ação com parâmetros (API do 4clip: PluginAction e as funções do hinário), como
    // {"value": "2"} ou {"number": "15", "hymnal": "Harpa Cristã"}; valores sempre texto.
    // Acrescentado sem mudar ApiVersion: o padrão roda a ação sem parâmetros e recusa (false)
    // quando vêm parâmetros, que o plugin não saberia ler.
    virtual bool runActionWith(const QString &actionId, InputId input, const QVariantMap &params)
    {
        return params.isEmpty() && runAction(actionId, input);
    }
    // Uma consulta pela API do 4clip: devolve dados sem mudar nada (ex.: "meuhinario.search" com
    // {"query": "graça", "limit": "20"} → {"results": [...]}); valores dos parâmetros sempre
    // texto. Os campos devolvidos vão na resposta da função. nullopt: o plugin não conhece a
    // consulta. Acrescentado sem mudar ApiVersion: o padrão não conhece nenhuma.
    virtual std::optional<QVariantMap> query(const QString &queryId, const QVariantMap &params)
    {
        Q_UNUSED(queryId)
        Q_UNUSED(params)
        return std::nullopt;
    }
    // Prévia do "Adicionar input" de um tipo com InputType::draftPreview: desenhe o que um input
    // novo com `draft.state` mostraria ao ser adicionado e mande por PluginHost::setDraftFrame
    // (já aqui dentro ou depois, ex.: dado buscado na rede). Não crie input nem mude o que os
    // inputs do plugin mostram, filas ou o que está no ar (só caches de leitura podem encher).
    // Um rascunho novo substitui o anterior. false: sem prévia (o diálogo mostra um aviso).
    // Acrescentado sem mudar ApiVersion: o padrão não tem prévia.
    virtual bool showDraft(const Draft &draft)
    {
        Q_UNUSED(draft)
        return false;
    }
    // O diálogo fechou ou o rascunho deixou de ser deste plugin: pare de mandar quadros.
    virtual void clearDraft() {}
    // O idioma mudou: registre os textos de novo se o plugin guardou algum.
    virtual void retranslate() {}
};

} // namespace fourclip::plugin
