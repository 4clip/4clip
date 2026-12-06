#pragma once

#include "BrowserSource.h"
#include "Input.h"

#include <QHash>
#include <QImage>
#include <QString>

namespace fourclip {

// O último quadro de um input de plugin: a imagem em memória (os plugins que vêm com o 4clip) ou o
// arquivo (plugins em processo separado). Só um dos dois; os dois vazios = transparente.
struct PluginFrame
{
    QString file;
    QImage image;
};

// O que cada input de plugin mostra no motor: o último quadro (setInputFrameImage, setInputFrame) e a página
// (setInputWebPage), lembrados para reaplicar quando a cena é refeita (outro preset, outro
// formato). Cada lembrança guarda o plugin dono: se o mesmo id passa a ser de outro plugin (ou
// deixa de ser input de plugin) noutro preset, ela é esquecida, para a página de um não cobrir
// o input do outro.
class PluginOutputs
{
public:
    // `owner`: o plugin do input agora (vazio se o motor ainda não conhece o input).
    void setFrame(InputId input, const QString &owner, const PluginFrame &frame);
    void setPage(InputId input, const QString &owner, const BrowserSource &page);
    // Cena (re)feita para `input`: esquece o que era de outro dono.
    void adopt(const Input &input);
    void forget(InputId input);

    // Vazio sem quadro ou sem página.
    PluginFrame frame(InputId input) const { return m_frames.value(input); }
    bool hasFrame(InputId input) const { return m_frames.contains(input); }
    BrowserSource page(InputId input) const { return m_pages.value(input); }
    bool hasPage(InputId input) const { return m_pages.contains(input); }

private:
    void claim(InputId input, const QString &owner);

    QHash<InputId, PluginFrame> m_frames;
    QHash<InputId, BrowserSource> m_pages;
    QHash<InputId, QString> m_owners;
};

} // namespace fourclip
