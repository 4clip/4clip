#pragma once

#include <QHash>
#include <QImage>
#include <QString>

namespace fourclip::plugincommon {

// Os quadros PNG dos inputs de um plugin numa pasta: cada imagem vai a um arquivo novo (a libobs
// só relê a imagem quando o nome do arquivo muda) e o quadro anterior do mesmo input é apagado.
// Quadros de uma execução anterior saem ao criar. `compression` (0–100, -1: padrão do Qt) vale
// para quem regrava muito (o Placar, um quadro por segundo): menos compressão, menos CPU.
// Quem desenha é o plugin (o Placar) ou o FrameWriter (letras).
class FrameFiles
{
public:
    static constexpr int DefaultCompression = -1;

    explicit FrameFiles(QString directory, int compression = DefaultCompression);

    // Caminho do PNG gravado; vazio se não conseguiu gravar.
    QString writeImage(int inputId, const QImage &image);
    void forget(int inputId);

private:
    QString m_directory;
    int m_compression = DefaultCompression;
    QHash<int, QString> m_current;
    int m_counter = 0;
};

} // namespace fourclip::plugincommon
