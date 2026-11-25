#pragma once

#include "BibleSlides.h"
#include "DisplayStyle.h"

#include <QString>

namespace fourclip::biblia {

// O que vai para a tela de um input: texto e referência, no formato do panel.html. O panel.html
// só desenha a referência embaixo do texto; com a referência "No topo", ela vira a primeira
// parte do texto e `reference` fica vazia.
struct ScreenText
{
    QString text;
    QString reference;

    // Referência "Salmos 23:1–3", com " · BT" se `showVersion` e " · 1/2" se o versículo foi
    // dividido.
    static ScreenText of(const BibleScreen &screen, const QString &bookName, int chapter, const QString &abbreviation,
        const DisplayStyle &style);

    bool operator==(const ScreenText &) const = default;
};

} // namespace fourclip::biblia
