#pragma once

#include "Input.h"
#include "PluginDrafts.h"

#include <QObject>
#include <QString>

#include <optional>

namespace fourclip {

// O pedido de prévia de um rascunho de plugin, do lado do DraftPreviewController (filho dele):
// pede ao plugin (PluginDrafts), cancela e devolve os quadros como sinais. O controlador decide
// quando pedir e o que mandar ao motor; esta classe só conhece o protocolo com o plugin.
class PluginDraftFeed : public QObject
{
    Q_OBJECT

public:
    explicit PluginDraftFeed(QObject *parent = nullptr);

    // O registro de plugins (criado depois do controlador). Trocar (ou soltar com nullptr) encerra
    // antes o pedido aberto no registro anterior: o dono dos dois solta o registro antes de
    // apagá-lo (~AppController), e a ordem de destruição dos filhos deixa de importar.
    void setDrafts(PluginDrafts *drafts);

    // Rascunho que não é de plugin, ou de plugin que desenha a prévia desse tipo.
    bool draws(const Input &draft) const;
    // Há pedido aberto para a mesma fonte que `draft` (nome e aba não contam).
    bool follows(const Input &draft) const;
    // O rascunho do pedido aberto (vazio sem pedido).
    const std::optional<Input> &requested() const { return m_requested; }

    // Substitui o pedido anterior. false: sem registro ou o plugin recusou (nada fica aberto).
    bool request(const Input &draft);
    void cancel();

signals:
    // O plugin desenhou o rascunho pedido; vazio: ainda não tem o que mostrar.
    void frameReady(const QString &imageFile);
    // O pedido acabou do lado do plugin (desativado, retirado): nada fica aberto.
    void ended();

private:
    PluginDrafts *m_drafts = nullptr;
    std::optional<Input> m_requested;
};

} // namespace fourclip
