#include "WeddingTemplate.h"

#include "TemplateParts.h"
#include "TemplateText.h"

namespace fourclip {
namespace WeddingTemplate {

using namespace TemplateParts;

namespace {

const QString Cameras = QStringLiteral("cameras");
const QString Ceremony = QStringLiteral("ceremony");

QList<Input> inputs()
{
    return {
        systemCamera(1, TemplateText::tr("Câmera Altar"), {Cameras}),
        camera(2, TemplateText::tr("Câmera Corredor"), {Cameras}),
        camera(3, TemplateText::tr("Câmera Geral"), {Cameras}),
        title(4, TemplateText::tr("Noivos"), {TemplateText::tr("[NOME] & [NOME]"), TemplateText::tr("[Data]")},
              {Ceremony}),
        lowerThird(5, TemplateText::tr("Homenageado"), {TemplateText::tr("[NOME]"), TemplateText::tr("[Pai da noiva]")},
                   {Ceremony}),
        video(6, TemplateText::tr("Vídeo dos noivos"), {Ceremony}),
        image(7, TemplateText::tr("Foto dos noivos"), {Ceremony}),
    };
}

Rundown plan()
{
    return rundown({{TemplateText::tr("Entrada"), {2, 6}},
                    {TemplateText::tr("Cerimônia"), {1, 4}},
                    {TemplateText::tr("Votos e alianças"), {1, 5}},
                    {TemplateText::tr("Saída"), {3}}});
}

} // namespace

ProjectTemplate info()
{
    return {QStringLiteral("wedding"), TemplateText::tr("Casamento"),
            TemplateText::tr("Altar, corredor e geral, nomes dos noivos, homenagens e gravação junto com a transmissão."),
            {TemplateText::tr("3 câmeras"), TemplateText::tr("Gravação"), TemplateText::tr("Títulos")},
            ProjectTemplate::Section::Event};
}

Project create()
{
    Project project;
    project.name = info().name;
    project.groups = {{Cameras, TemplateText::tr("Câmeras"), TabBlue},
                      {Ceremony, TemplateText::tr("Cerimônia"), TabPurple}};
    project.inputs = inputs();
    project.audioChannels = {master(), microphone(TemplateText::tr("Mic Celebrante"), DefaultDevice),
                             microphone(TemplateText::tr("Música"), {})};
    project.streaming.recordWithStream = true; // a cópia gravada é o que a família pede depois
    project.program = 1;
    project.preview = 2;
    project.rundown = plan();
    return project;
}

} // namespace WeddingTemplate
} // namespace fourclip
