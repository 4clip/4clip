#pragma once

#include <QSize>
#include <QString>
#include <QStringList>

#include <atomic>
#include <functional>

namespace fourclip {

// Páginas de um PDF como imagens, para os inputs de Slides.
// Aceita também a apresentação original (.pptx, .key…): abre a conversão dela no cache
// (SlideCache), que é um PDF ou já as imagens dos slides. Enquanto a conversão não existe, é
// como um arquivo vazio, sem erro: o SlideConversionController converte e recria a fonte
// quando termina.
// A renderização é feita uma vez por arquivo (e de novo se ele mudar) e fica em cache
// na pasta de cache do app, então abrir o mesmo evento de novo é instantâneo. Cada imagem é
// gravada inteira de uma vez (QSaveFile): a conversão pode preparar as páginas numa thread
// enquanto a interface pede as mesmas, sem nenhuma das duas ler uma imagem pela metade.
namespace SlideDeck {

// Acompanha renderPages fora da interface (SlideConversion).
struct RenderWatch
{
    std::function<void(int done, int total)> progress; // a cada página pronta (pode ser vazio)
    const std::atomic_bool *canceled = nullptr; // true = para sem erro e devolve vazio
};

// Total de páginas; 0 se o arquivo não abre (ou ainda não foi convertido).
int pageCount(const QString &file);

// Caminhos PNG de cada página, cabendo em `size` sem distorcer (fundo branco). Imagens que o
// próprio programa gravou ao converter voltam como estão (a fonte as ajusta ao quadro).
// Em caso de falha devolve vazio e explica em `error`. Sem arquivo (caminho vazio), devolve
// vazio sem erro.
QStringList renderPages(const QString &file, QSize size, QString *error, const RenderWatch &watch = {});

} // namespace SlideDeck
} // namespace fourclip
