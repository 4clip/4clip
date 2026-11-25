#include "ConferenceTemplate.h"

#include "TemplateParts.h"
#include "TemplateText.h"

namespace fourclip {
namespace ConferenceTemplate {

using namespace TemplateParts;

namespace {

const QString Cameras = QStringLiteral("cameras");
const QString Talks = QStringLiteral("talks");

QList<Input> inputs()
{
    return {
        systemCamera(1, TemplateText::tr("Câmera Palco"), {Cameras}),
        camera(2, TemplateText::tr("Câmera Plateia"), {Cameras}),
        slides(3, TemplateText::tr("Slides da palestra"), {Talks}),
        lowerThird(4, TemplateText::tr("Palestrante"),
                   {TemplateText::tr("[NOME DO PALESTRANTE]"), TemplateText::tr("[Cargo · organização]")}, {Talks}),
        title(5, TemplateText::tr("Abertura"),
              {TemplateText::tr("[NOME DO EVENTO]"), TemplateText::tr("[Data · local]")}, {Talks}),
        image(6, TemplateText::tr("Logo do evento"), {Talks}),
        video(7, TemplateText::tr("Vinheta de intervalo"), {Talks}),
    };
}

Rundown plan()
{
    return rundown({{TemplateText::tr("Abertura"), {5}},
                    {TemplateText::tr("Palestra"), {1, 3, 4}},
                    {TemplateText::tr("Intervalo"), {7}},
                    {TemplateText::tr("Encerramento"), {2}}});
}

} // namespace

ProjectTemplate info()
{
    return {QStringLiteral("conference"), TemplateText::tr("Conferência ou palestra"),
            TemplateText::tr("Palco e plateia, slides do palestrante, nome e cargo em lower third e intervalo."),
            {TemplateText::tr("2 câmeras"), TemplateText::tr("Slides"), TemplateText::tr("Lower third")},
            ProjectTemplate::Section::Event};
}

Project create()
{
    Project project;
    project.name = info().name;
    project.groups = {{Cameras, TemplateText::tr("Câmeras"), TabBlue},
                      {Talks, TemplateText::tr("Palestras"), TabAmber}};
    project.inputs = inputs();
    project.audioChannels = {master(), microphone(TemplateText::tr("Mic Palco"), DefaultDevice),
                             microphone(TemplateText::tr("Mic Plateia"), {})};
    project.program = 1;
    project.preview = 2;
    // Sem overlay ligado: título e imagem sem arquivo cobririam o program; o operador liga quando quiser.
    project.rundown = plan();
    return project;
}

} // namespace ConferenceTemplate
} // namespace fourclip
