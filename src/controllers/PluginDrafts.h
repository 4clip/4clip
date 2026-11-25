#pragma once

#include "Input.h"

#include <QString>

#include <functional>

namespace fourclip {

// Prévia de rascunhos de input de plugin, como o DraftPreviewController a vê. Implementado no
// host dos plugins (PluginDraftRequests); o controlador não conhece plugin nenhum.
class PluginDrafts
{
public:
    // Quem pediu a prévia de um rascunho recebe por aqui o que o plugin devolve.
    struct Listener
    {
        // Quadro do rascunho: arquivo de imagem 16:9; vazio = o plugin ainda não tem o que mostrar.
        std::function<void(const QString &imageFile)> frame;
        // O pedido acabou sem clearDraft (o plugin foi desativado ou retirado).
        std::function<void()> ended;
    };

    virtual ~PluginDrafts() = default;

    // O plugin do rascunho está ativo e desenha a prévia desse tipo.
    virtual bool drawsDraft(const Input &draft) const = 0;
    // Pede ao plugin o quadro do rascunho (substitui o pedido anterior). `listener.frame` pode ser
    // chamado já dentro desta chamada e de novo depois, até clearDraft. false: o plugin recusou.
    virtual bool showDraft(const Input &draft, Listener listener) = 0;
    // Esquece o pedido: o plugin para de desenhar e o listener não é mais chamado.
    virtual void clearDraft() = 0;
};

} // namespace fourclip
