#include "BasicTemplates.h"

#include "TemplateParts.h"
#include "TemplateText.h"

namespace fourclip {
namespace BasicTemplates {

using namespace TemplateParts;

ProjectTemplate emptyInfo()
{
    return {QStringLiteral("empty"), TemplateText::tr("Novo preset vazio"), TemplateText::tr("1080p30, sem inputs."),
            {}, ProjectTemplate::Section::Start};
}

Project empty()
{
    Project project;
    project.name = TemplateText::tr("Novo preset");
    project.audioChannels = {master()};
    return project;
}

ProjectTemplate twoCamerasInfo()
{
    return {QStringLiteral("twoCameras"), TemplateText::tr("Evento com 2 câmeras"),
            TemplateText::tr("Púlpito e geral, mesa de som, logo e lower third do pregador."),
            {TemplateText::tr("2 câmeras"), TemplateText::tr("Áudio da mesa"), TemplateText::tr("Lower third")},
            ProjectTemplate::Section::Basic};
}

Project twoCameras()
{
    Project project;
    project.name = TemplateText::tr("Evento com 2 câmeras");
    const QString cameras = QStringLiteral("cameras");
    project.groups = {{cameras, TemplateText::tr("Câmeras"), TabBlue}};
    Input preacher = lowerThird(3, TemplateText::tr("Pregador"),
                                {TemplateText::tr("[NOME DO PREGADOR]"), TemplateText::tr("[Tema da mensagem]")}, {});
    project.inputs = {systemCamera(1, TemplateText::tr("Câmera Púlpito"), {cameras}),
                      camera(2, TemplateText::tr("Câmera Geral"), {cameras}), preacher,
                      image(4, TemplateText::tr("Logo da igreja"), {})};
    project.audioChannels = {master(), microphone(TemplateText::tr("Mesa de som"), DefaultDevice)};
    project.program = 1;
    project.preview = 2;
    return project;
}

ProjectTemplate simpleStreamInfo()
{
    return {QStringLiteral("simpleStream"), TemplateText::tr("Transmissão simples"),
            TemplateText::tr("Uma câmera e um vídeo de abertura. Bom para começar."),
            {TemplateText::tr("1 câmera"), TemplateText::tr("Vinheta")}, ProjectTemplate::Section::Basic};
}

Project simpleStream()
{
    Project project;
    project.name = TemplateText::tr("Transmissão simples");
    project.inputs = {systemCamera(1, TemplateText::tr("Câmera"), {}),
                      video(2, TemplateText::tr("Vinheta de abertura"), {})};
    project.audioChannels = {master(), microphone(TemplateText::tr("Microfone"), DefaultDevice)};
    project.program = 1;
    project.preview = 2;
    return project;
}

} // namespace BasicTemplates
} // namespace fourclip
