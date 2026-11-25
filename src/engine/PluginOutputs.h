#pragma once

#include "BrowserSource.h"
#include "Input.h"

#include <QHash>
#include <QString>

namespace fourclip {

// O que cada input de plugin mostra no motor: o último quadro (setInputFrame) e a página
// (setInputWebPage), lembrados para reaplicar quando a cena é refeita (outro preset, outro
// formato). Cada lembrança guarda o plugin dono: se o mesmo id passa a ser de outro plugin (ou
// deixa de ser input de plugin) noutro preset, ela é esquecida, para a página de um não cobrir
// o input do outro.
class PluginOutputs
{
public:
    // `owner`: o plugin do input agora (vazio se o motor ainda não conhece o input).
    void setFrame(InputId input, const QString &owner, const QString &imageFile);
    void setPage(InputId input, const QString &owner, const BrowserSource &page);
    // Cena (re)feita para `input`: esquece o que era de outro dono.
    void adopt(const Input &input);
    void forget(InputId input);

    // Vazio sem quadro ou sem página.
    QString frame(InputId input) const { return m_frames.value(input); }
    bool hasFrame(InputId input) const { return m_frames.contains(input); }
    BrowserSource page(InputId input) const { return m_pages.value(input); }
    bool hasPage(InputId input) const { return m_pages.contains(input); }

private:
    void claim(InputId input, const QString &owner);

    QHash<InputId, QString> m_frames;
    QHash<InputId, BrowserSource> m_pages;
    QHash<InputId, QString> m_owners;
};

} // namespace fourclip
