#pragma once

#include "Project.h"

#include <QList>
#include <QString>
#include <QStringList>

namespace fourclip {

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
// Vídeos e trilhas de stinger dos botões de transição que não existem.
QStringList missingIn(const TransitionButtons &buttons);

} // namespace MissingMedia
} // namespace fourclip
