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

// Arquivos de imagem, vídeo, slides e itens de lista do projeto que não existem.
QList<MissingFile> find(const Project &project);

} // namespace MissingMedia
} // namespace take
