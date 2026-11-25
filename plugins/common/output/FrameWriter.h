#pragma once

#include "FrameFiles.h"
#include "SlideRenderer.h"

#include <QString>

namespace fourclip::plugincommon {

// Desenha a tela de letra de um input (SlideRenderer) e grava num PNG novo (FrameFiles), para o
// Meu Hinário e a Bíblia. Quem já desenha a própria imagem (o Placar) usa só o FrameFiles.
class FrameWriter
{
public:
    explicit FrameWriter(QString directory);

    // Caminho do PNG gravado; vazio se não conseguiu gravar.
    QString write(int inputId, const PresentationSetting &setting, const Slide &slide, const RenderOptions &options);
    void forget(int inputId) { m_files.forget(inputId); }

private:
    FrameFiles m_files;
    SlideRenderer m_renderer;
};

} // namespace fourclip::plugincommon
