#pragma once

#include "InputKind.h"

#include <QList>
#include <QString>
#include <QStringList>

namespace fourclip {

// Arquivos soltos na janela (arrastados do Finder ou do Explorer), já com o tipo de input de cada
// um. Regras:
//   - imagem → Imagem; vídeo ou áudio → Vídeo e áudio; PDF ou apresentação (.pptx, .ppt, .key,
//     .odp, ver SlideFiles) → Slides (as mesmas extensões do "Adicionar input", ver MediaItem);
//   - a ordem é a do arraste;
//   - uma pasta entra com os arquivos aceitos de dentro dela, em ordem de nome ("2" antes de
//     "10"); os outros arquivos dela, as subpastas e os ocultos ficam de fora sem aviso (uma
//     pasta de culto traz miniaturas, .txt...), e uma pasta sem nenhum arquivo aceito vai para
//     `skipped`;
//   - tipo que o 4clip não abre, endereço que não é arquivo local ou caminho que não existe vai
//     para `skipped` (pelo nome do arquivo), para o aviso ao operador.
struct DroppedFile
{
    QString path;
    InputKind::Value kind = InputKind::Video;
};

struct DroppedFiles
{
    QList<DroppedFile> accepted;
    QStringList skipped;

    static DroppedFiles fromPaths(const QStringList &paths);
    // Tipo de input para o arquivo, pela extensão; false se o 4clip não cria input dele.
    static bool kindOf(const QString &path, InputKind::Value *kind);

private:
    void addPath(const QString &path);
    void addFolder(const QString &path);
};

} // namespace fourclip
