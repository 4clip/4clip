#include "ChurchTemplate.h"

#include "TemplateParts.h"
#include "TemplateText.h"

namespace take {
namespace ChurchTemplate {

using namespace TemplateParts;

namespace {

const QString Cameras = QStringLiteral("cameras");
const QString Worship = QStringLiteral("louvor");
const QString Word = QStringLiteral("palavra");
const QString Notices = QStringLiteral("avisos");

QList<Group> groups()
{
    return {{Cameras, TemplateText::tr("Câmeras"), TabBlue},
            {Worship, TemplateText::tr("Louvor"), TabPurple},
            {Word, TemplateText::tr("Palavra"), TabAmber},
            {Notices, TemplateText::tr("Avisos"), TabTeal}};
}

QList<Input> inputs()
{
    return {
        systemCamera(1, TemplateText::tr("Câmera Púlpito"), {Cameras, Word}),
        camera(2, TemplateText::tr("Câmera Geral"), {Cameras}),
        camera(3, TemplateText::tr("Câmera Louvor"), {Cameras, Worship}),
        title(4, TemplateText::tr("Boas-vindas"),
              {TemplateText::tr("SEJA BEM-VINDO"), TemplateText::tr("[Nome da igreja]")}, {Worship}),
        lowerThird(5, TemplateText::tr("Pregador"),
                   {TemplateText::tr("[NOME DO PREGADOR]"), TemplateText::tr("[Tema da mensagem]")}, {Word}),
        video(6, TemplateText::tr("Vinheta de abertura"), {Worship}),
        slides(7, TemplateText::tr("Avisos da semana"), {Notices}),
        image(8, TemplateText::tr("Logo da igreja"), {Notices}),
    };
}

Rundown plan()
{
    return rundown({{TemplateText::tr("Abertura"), {6, 4}},
                    {TemplateText::tr("Louvor"), {3}},
                    {TemplateText::tr("Palavra"), {1, 5}},
                    {TemplateText::tr("Avisos"), {7}},
                    {TemplateText::tr("Encerramento"), {2}}});
}

} // namespace

ProjectTemplate info()
{
    // "Culto" é o nome que o operador procura; os outros textos do modelo falam de "evento".
    return {QStringLiteral("church"), TemplateText::tr("Culto"),
            TemplateText::tr("Púlpito, geral e louvor, lower third do pregador, avisos, logo e roteiro do evento."),
            {TemplateText::tr("3 câmeras"), TemplateText::tr("Lower third"), TemplateText::tr("Roteiro")},
            ProjectTemplate::Section::Event};
}

Project create()
{
    Project project;
    project.name = info().name;
    project.groups = groups();
    project.inputs = inputs();
    project.audioChannels = {master(), microphone(TemplateText::tr("Mesa de som"), DefaultDevice, MasterAndBusA),
                             microphone(TemplateText::tr("Mic Púlpito"), {}, MasterAndBusA)};
    project.program = 1;
    project.preview = 2;
    // Sem overlay ligado: título e imagem sem arquivo cobririam o program; o operador liga quando quiser.
    project.rundown = plan();
    return project;
}

} // namespace ChurchTemplate
} // namespace take
