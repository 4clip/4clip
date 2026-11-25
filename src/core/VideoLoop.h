#pragma once

#include <QString>
#include <QVariantMap>

namespace fourclip {

struct Input;

// "Repetir" de um input Vídeo (settings["loop"]). Muda na mesma fonte (Engine::setMediaLooping),
// sem recriar: no ar, o vídeo segue de onde está. Quem muda: o ↻ da barra de mídia e o "Repetir"
// das propriedades. O painel de propriedades guarda o rascunho de quando abriu, então ele só
// muda a repetição se o operador mexeu nela no painel; senão vale a do input (a do ↻).
namespace VideoLoop {

QString key();
bool of(const Input &input);
// Só Vídeo: a repetição da Lista é da sequência e só muda ao refazer a fonte.
bool appliesTo(const Input &input);
// A repetição mudou entre duas versões do mesmo Vídeo.
bool changed(const Input &before, const Input &after);
// Configurações que recriam a fonte: as do input sem a repetição do Vídeo.
QVariantMap sourceSettings(const Input &input);

// Rascunho do painel de propriedades: guarda a repetição de quando abriu.
void markOpened(QVariantMap &draft, const Input &input);
// Ao aplicar o painel: se a repetição do rascunho é a de quando abriu, fica a do input atual.
void keepCurrent(Input &input, const Input &current, const QVariantMap &draft);

} // namespace VideoLoop

} // namespace fourclip
