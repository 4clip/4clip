#pragma once

#include "BibleReading.h"
#include "BibleSlides.h"
#include "DisplayStyle.h"
#include "PanelStyle.h"
#include "PassageText.h"
#include "RenderOptions.h"
#include "Slide.h"

#include <QList>

namespace fourclip::biblia {

// O que o panel.html (ou o quadro PNG) recebe para mostrar uma tela.
struct ReadingFrame
{
    plugincommon::PresentationSetting setting;
    plugincommon::Slide slide;
    plugincommon::RenderOptions options;

    bool operator==(const ReadingFrame &) const = default;
};

// Telas e quadro de uma leitura num estilo de input. Só lê (PassageText): sem versão carregada
// não há telas e o quadro é só o fundo (oculto). Classe de valor.
class ReadingView
{
public:
    explicit ReadingView(PassageText text);

    const PassageText &text() const { return m_text; }
    // Telas da passagem atual no estilo (BibleSlides::create); vazio sem passagem ou sem versão.
    QList<BibleScreen> screensFor(const DisplayStyle &style, const BibleReading &reading) const;
    // A tela atual; texto vazio e oculto quando não há tela (só o fundo do modelo).
    ReadingFrame frameOf(const DisplayStyle &style, const BibleReading &reading) const;
    // "Salmos 23:1" (ou "Salmos 23:28–29") da tela; vazio se não há.
    QString screenReference(const BibleScreen &screen, const BibleReading &reading) const;

private:
    PassageText m_text;
};

} // namespace fourclip::biblia
