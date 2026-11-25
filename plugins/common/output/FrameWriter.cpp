#include "FrameWriter.h"

#include <utility>

namespace fourclip::plugincommon {

FrameWriter::FrameWriter(QString directory)
    : m_files(std::move(directory))
{
}

QString FrameWriter::write(int inputId, const PresentationSetting &setting, const Slide &slide,
                           const RenderOptions &options)
{
    return m_files.writeImage(inputId, m_renderer.render(setting, slide, options));
}

} // namespace fourclip::plugincommon
