#include "PodcastTemplate.h"

#include "TemplateParts.h"
#include "TemplateText.h"

namespace fourclip {
namespace PodcastTemplate {

using namespace TemplateParts;

namespace {

const QString Cameras = QStringLiteral("cameras");
const QString Graphics = QStringLiteral("graphics");

QList<Input> inputs()
{
    return {
        systemCamera(1, TemplateText::tr("Câmera Apresentador"), {Cameras}),
        camera(2, TemplateText::tr("Câmera Convidado"), {Cameras}),
        camera(3, TemplateText::tr("Câmera Geral"), {Cameras}),
        lowerThird(4, TemplateText::tr("Apresentador"),
                   {TemplateText::tr("[NOME]"), TemplateText::tr("[Nome do programa]")}, {Graphics}),
        lowerThird(5, TemplateText::tr("Convidado"),
                   {TemplateText::tr("[NOME DO CONVIDADO]"), TemplateText::tr("[Quem é]")}, {Graphics}),
        image(6, TemplateText::tr("Logo do programa"), {Graphics}),
        video(7, TemplateText::tr("Abertura"), {Graphics}),
    };
}

} // namespace

ProjectTemplate info()
{
    return {QStringLiteral("podcast"), TemplateText::tr("Podcast ou entrevista"),
            TemplateText::tr("Apresentador, convidado e geral, um microfone para cada e nomes em lower third."),
            {TemplateText::tr("3 câmeras"), TemplateText::tr("2 microfones"), TemplateText::tr("Lower third")},
            ProjectTemplate::Section::Event};
}

Project create()
{
    Project project;
    project.name = info().name;
    project.groups = {{Cameras, TemplateText::tr("Câmeras"), TabBlue},
                      {Graphics, TemplateText::tr("Grafismos"), TabAmber}};
    project.inputs = inputs();
    project.audioChannels = {master(), microphone(TemplateText::tr("Mic Apresentador"), DefaultDevice),
                             microphone(TemplateText::tr("Mic Convidado"), {})};
    // Chamada de vídeo recebe o program, não o preview; continua desligada até o operador ligar.
    sendProgramTo(project.outputs, OutputDestination::Kind::VirtualCamera);
    project.program = 1;
    project.preview = 2;
    // Sem overlay ligado: título e imagem sem arquivo cobririam o program; o operador liga quando quiser.
    return project;
}

} // namespace PodcastTemplate
} // namespace fourclip
