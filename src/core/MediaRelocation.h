#pragma once

#include "Input.h"
#include "MediaPaths.h"

#include <QList>
#include <QString>

namespace fourclip {

// Um arquivo que mudou de lugar: o caminho antigo (faltando) e o novo.
struct Relocation
{
    QString from;
    QString to;

    bool operator==(const Relocation &) const = default;
};

// "Localizar…": o operador aponta onde está um arquivo que sumiu; o 4clip troca o caminho em
// todos os inputs que o usam e procura os outros faltando a partir do lugar novo.
namespace MediaRelocation {

// Como o arquivo escolhido se compara ao que falta.
enum class Match {
    Same,      // mesmo nome
    OtherName, // mesmo tipo de mídia, outro nome (vale, mas o operador é avisado)
    OtherType, // outro tipo (ex.: imagem no lugar de vídeo): recusado
    Missing,   // o arquivo escolhido não existe
};
Match compare(const QString &missingFile, const QString &chosen);

// A troca escolhida primeiro e, depois, os outros arquivos faltando achados a partir dela:
// mesma estrutura de pastas abaixo da raiz que mudou (…/antiga/midias/b.png →
// …/nova/midias/b.png) ou o mesmo nome na pasta nova. Este último só vale para nomes que o
// projeto não usa em pastas diferentes: com dois "abertura.mp4", trocaria um pelo outro.
QList<Relocation> plan(const QList<Input> &inputs, const Relocation &chosen);

// Troca os caminhos nos inputs; devolve os ids dos que mudaram. Se o arquivo principal mudou
// de nome, o detalhe da grade ("Imagem · logo.png") passa a mostrar o nome novo.
QList<InputId> apply(QList<Input> &inputs, const QList<Relocation> &relocations);
MediaPaths::PathMap pathMap(const QList<Relocation> &relocations);
// "Imagem · logo.png" → "Imagem · logo-nova.png"; outro detalhe fica como está.
QString renamedDetail(const QString &detail, const QString &oldFile, const QString &newFile);

} // namespace MediaRelocation
} // namespace fourclip
