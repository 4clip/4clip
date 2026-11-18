#pragma once

#include <QList>
#include <QString>

namespace take::meuhinario {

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

// Port de `createSlides` e `clampSlide` (resources/js/lib/presentation.ts do Meu Hinário).
// Os vetores de teste de presentation.test.ts estão em tests/tst_mh_slides.cpp: mudou lá,
// muda aqui.
namespace Slides {

inline constexpr int MinLinesPerSlide = 1;
inline constexpr int MaxLinesPerSlide = 6;

// Divide a letra em telas de até `linesPerSlide` linhas (limitado a 1–6). Músicas separadas
// por '\f'; estrofes por linha vazia; estrofe com alguma linha começando por '*' é refrão.
// Cada música com conteúdo termina numa tela `end` vazia, que também conta como estrofe
// (assim a música seguinte nunca repete o `verse` dela).
QList<Slide> create(const QString &lyric, int linesPerSlide);

// Índice válido mais próximo de `index` numa lista de `count` telas; -1 se está vazia.
int clampIndex(int index, int count);

} // namespace Slides

} // namespace take::meuhinario
