#pragma once

#include "MatchTypes.h"

#include <QColor>
#include <QList>
#include <QString>

namespace fourclip::placar {

// Uma das cores fixas dos times. O rótulo ("Vermelho") é traduzido no app pela chave.
struct TeamColor
{
    QString key; // "red"
    QColor color;
};

// Cores dos times são dado do jogo, não do tema: ficam aqui e chegam ao QML pelo controlador.
// O estado guarda a cor em hex, para "Outra cor" caber.
namespace TeamColors {

QList<TeamColor> all();               // as 12, na ordem das amostras
QColor colorOf(const QString &key);   // inválida se a chave não existe
QString keyOf(const QColor &color);   // vazia se não é uma das 12 ("Outra cor")
QColor defaultFor(Side side);         // casa vermelho, visitante azul
QColor textOn(const QColor &background); // preto ou branco, o que tiver mais contraste

} // namespace TeamColors

} // namespace fourclip::placar
