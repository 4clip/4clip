#include "SportsTemplate.h"

#include "TemplateParts.h"
#include "TemplateText.h"

namespace take {
namespace SportsTemplate {

using namespace TemplateParts;

namespace {

const QString Cameras = QStringLiteral("cameras");
const QString Graphics = QStringLiteral("graphics");
constexpr double SportsFps = 60.0;
constexpr InputId ScoreboardInput = 4;
// O plugin Placar (plugins/placar), só como texto: o core não depende dele.
const QString PlacarPluginId = QStringLiteral("app.take.placar");
const QString ScoreboardType = QStringLiteral("scoreboard");

QList<Input> inputs()
{
    // O placar é o substituto da vaga do plugin Placar (pluginSlots): sem o plugin ativo, fica
    // um título comum, com os números editados à mão; o operador o liga num overlay.
    return {
        systemCamera(1, TemplateText::tr("Câmera Principal"), {Cameras}),
        camera(2, TemplateText::tr("Câmera Detalhe"), {Cameras}),
        camera(3, TemplateText::tr("Câmera Banco"), {Cameras}),
        title(ScoreboardInput, TemplateText::tr("Placar"),
              {TemplateText::tr("CASA 0 × 0 VISITANTE"), TemplateText::tr("1º tempo")}, {Graphics}),
        lowerThird(5, TemplateText::tr("Jogador"),
                   {TemplateText::tr("[NOME DO JOGADOR]"), TemplateText::tr("[Time · número]")}, {Graphics}),
        title(6, TemplateText::tr("Intervalo"), {TemplateText::tr("INTERVALO"), TemplateText::tr("Voltamos já")},
              {Graphics}),
        image(7, TemplateText::tr("Logo do campeonato"), {Graphics}),
        video(8, TemplateText::tr("Vinheta de replay"), {Graphics}),
    };
}

} // namespace

ProjectTemplate info()
{
    return {QStringLiteral("sports"), TemplateText::tr("Evento esportivo"),
            TemplateText::tr("Câmera principal, detalhe e banco, placar pronto, replay ligado e 60 quadros por segundo."),
            {TemplateText::tr("3 câmeras"), TemplateText::tr("Placar"), TemplateText::tr("Replay"),
             TemplateText::tr("1080p60")},
            ProjectTemplate::Section::Event};
}

Project create()
{
    Project project;
    project.name = info().name;
    project.format = {1920, 1080, SportsFps};
    project.recording.multiCorder.replayEnabled = true; // o replay é a razão de ser do esporte no vMix
    project.groups = {{Cameras, TemplateText::tr("Câmeras"), TabBlue},
                      {Graphics, TemplateText::tr("Grafismos"), TabAmber}};
    project.inputs = inputs();
    project.audioChannels = {master(), microphone(TemplateText::tr("Narração"), DefaultDevice, MasterAndBusA),
                             microphone(TemplateText::tr("Som ambiente"), {})};
    project.program = 1;
    project.preview = 2;
    // Sem overlay ligado: título e imagem sem arquivo cobririam o program; o operador liga quando quiser.
    return project;
}

QList<TemplatePluginSlot> pluginSlots()
{
    // Estado vazio: o plugin cria o jogo com os padrões dele (futebol, "Casa" × "Visitante").
    const QString placar = TemplateText::tr("Placar");
    return {{ScoreboardInput, PlacarPluginId, ScoreboardType, QStringLiteral("%1 · %2").arg(placar, placar), {}}};
}

} // namespace SportsTemplate
} // namespace take
