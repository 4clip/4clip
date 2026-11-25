#pragma once

#include "Input.h"
#include "Project.h"

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

namespace fourclip {

// Uma mídia a empacotar: de onde vem e para onde vai na pasta de mídias do preset.
struct PackedFile
{
    QString source;
    QString target;
    qint64 bytes = 0;

    // Pendrive em FAT32 guarda a data em passos de 2 s: a cópia pode sair até 2 s diferente.
    static constexpr qint64 MtimeToleranceMs = 2000;

    // Já está lá: é o próprio arquivo, ou uma cópia com o mesmo tamanho e a mesma data
    // (com a folga de MtimeToleranceMs).
    bool isUpToDate() const;
};

// "Empacotar mídias junto": o que copiar para "<pasta do .4clip>/<nome do .4clip> - mídias/".
// Arquivos faltando ficam de fora (e são listados para o aviso). Nomes iguais de pastas
// diferentes ganham sufixo: "abertura.mp4", "abertura (2).mp4". Um arquivo que já está na
// pasta e não é a cópia em dia do mesmo original nunca é sobrescrito: a cópia ganha sufixo.
struct MediaPackPlan
{
    // Nome fixo (não traduzido): trocar o idioma não pode criar outra pasta e copiar tudo de novo.
    static constexpr auto FolderSuffix = " - mídias";

    QString folder;
    QList<PackedFile> files;
    QStringList missing;

    static QString folderFor(const QString &presetPath);
    // O arquivo está numa pasta "<qualquer nome> - mídias" logo dentro da pasta do .4clip
    // (a deste preset ou a de outro salvo ao lado, ou de um .4clip renomeado).
    static bool isPackedMedia(const QString &file, const QString &presetFolder);
    static MediaPackPlan make(const QList<Input> &inputs, const QString &presetPath);
    // Os arquivos dos inputs e os stingers dos botões de transição.
    static MediaPackPlan make(const Project &project, const QString &presetPath);
    static MediaPackPlan make(const QStringList &files, const QString &presetPath);

    qint64 totalBytes() const;
    qint64 bytesToCopy() const;
    // Caminho original → caminho empacotado, para gravar o .4clip.
    QHash<QString, QString> targets() const;
};

} // namespace fourclip
