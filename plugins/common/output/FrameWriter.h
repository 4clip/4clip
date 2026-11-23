#pragma once

#include "SlideRenderer.h"

#include <QHash>
#include <QImage>
#include <QString>

namespace take::plugincommon {

// Desenha a tela de um input e grava num PNG novo (a libobs só relê a imagem quando o nome do
// arquivo muda). Apaga o quadro anterior do mesmo input. `compression` (0–100, -1: padrão do Qt)
// vale para quem regrava muito (o Placar, um quadro por segundo): menos compressão, menos CPU.
class FrameWriter
{
public:
    static constexpr int DefaultCompression = -1;

    explicit FrameWriter(QString directory, int compression = DefaultCompression);

    // Caminho do PNG gravado; vazio se não conseguiu gravar.
    QString write(int inputId, const PresentationSetting &setting, const Slide &slide, const RenderOptions &options);
    // O mesmo para uma imagem já desenhada pelo plugin.
    QString writeImage(int inputId, const QImage &image);
    void forget(int inputId);

private:
    QString m_directory;
    int m_compression = DefaultCompression;
    SlideRenderer m_renderer;
    QHash<int, QString> m_current;
    int m_counter = 0;
};

} // namespace take::plugincommon
