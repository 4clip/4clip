#pragma once

#include <QList>
#include <QVariantList>

namespace fourclip {

class InputModel;

// Fontes que uma saída ou um quadro do multiview podem mostrar, para as listas do QML:
// {id: OutputSource::key(), kind, number (inputs), name (inputs)}. O QML monta o texto
// traduzido ("Input 3 · Câmera"), para o idioma trocar ao vivo.
namespace OutputSourceChoices {

enum class Multiview { Include, Exclude };

QVariantList build(const InputModel &inputs, Multiview multiview);

// Mudança de dados nos inputs que altera as listas (nome ou número; não a posição da mídia).
bool affectsChoices(const QList<int> &roles);

} // namespace OutputSourceChoices
} // namespace fourclip
