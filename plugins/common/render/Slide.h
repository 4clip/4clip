#pragma once

#include <QString>

namespace fourclip::plugincommon {

// Uma tela da letra. `verse` e `offset` dizem de onde ela veio (estrofe e linha inicial
// dentro dela), para que inputs com linhas por tela diferentes achem a mesma posição.
struct Slide
{
    QString text;
    bool chorus = false;
    bool end = false; // tela vazia que fecha cada música
    int verse = 0;    // estrofe (bloco não vazio), 0-based, contada no hino inteiro
    int offset = 0;   // primeira linha da tela dentro da estrofe

    bool operator==(const Slide &) const = default;
};

} // namespace fourclip::plugincommon
