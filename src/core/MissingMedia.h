#pragma once

#include "Project.h"

#include <QList>
#include <QString>

namespace take {

// Arquivo usado por um input que não existe mais no disco (foi movido ou apagado).
struct MissingFile
{
    InputId input = NoInput;
    QString inputName;
    QString file;
};

namespace MissingMedia {

// Arquivos de imagem, vídeo, slides e itens de lista que não existem (ver MediaPaths).
QList<MissingFile> find(const QList<Input> &inputs);
QList<MissingFile> find(const Project &project);
// Quantos arquivos do input não existem.
int countIn(const Input &input);

} // namespace MissingMedia
} // namespace take
