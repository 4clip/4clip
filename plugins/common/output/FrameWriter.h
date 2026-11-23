#pragma once

#include "SlideRenderer.h"

#include <QHash>
#include <QString>

namespace take::plugincommon {

// Desenha a tela de um input e grava num PNG novo (a libobs só relê a imagem quando o nome do
// arquivo muda). Apaga o quadro anterior do mesmo input.
class FrameWriter
{
public:
    explicit FrameWriter(QString directory);

    // Caminho do PNG gravado; vazio se não conseguiu gravar.
    QString write(int inputId, const PresentationSetting &setting, const Slide &slide, const RenderOptions &options);
    void forget(int inputId);

private:
    QString m_directory;
    SlideRenderer m_renderer;
    QHash<int, QString> m_current;
    int m_counter = 0;
};

} // namespace take::plugincommon
