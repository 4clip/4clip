#include "ProjectTemplates.h"

#include "DemoProject.h"

#include <QCoreApplication>

#include <utility>

namespace take {
namespace ProjectTemplates {

namespace {

// Q_DECLARE_TR_FUNCTIONS fixa o contexto: o lupdate grava o mesmo que o Text::tr() procura.
struct Text
{
    Q_DECLARE_TR_FUNCTIONS(ProjectTemplates)
};

const QString DefaultDevice = QStringLiteral("default");

Input makeInput(InputId id, const QString &name, InputKind::Value kind, const QString &detail,
                QVariantMap settings = {})
{
    Input input;
    input.id = id;
    input.name = name;
    input.kind = kind;
    input.detail = detail;
    input.settings = std::move(settings);
    return input;
}

AudioChannel master()
{
    AudioChannel channel;
    channel.name = Text::tr("Master");
    channel.master = true;
    return channel;
}

AudioChannel microphone(const QString &name)
{
    AudioChannel channel;
    channel.name = name;
    channel.device = DefaultDevice;
    return channel;
}

Project empty()
{
    Project project;
    project.name = Text::tr("Novo preset");
    project.audioChannels = {master()};
    return project;
}

Project twoCameras()
{
    Project project;
    project.name = Text::tr("Evento com 2 câmeras");
    const QString cameras = QStringLiteral("cameras");
    project.groups = {{cameras, Text::tr("Câmeras"), QColor(0x4F, 0x8B, 0xFF)}};
    Input pulpit = makeInput(1, Text::tr("Câmera Púlpito"), InputKind::Camera,
                             Text::tr("Câmera · padrão do sistema"), {{QStringLiteral("device"), DefaultDevice}});
    pulpit.groups = {cameras};
    Input wide = makeInput(2, Text::tr("Câmera Geral"), InputKind::Camera, Text::tr("Câmera"));
    wide.groups = {cameras};
    Input preacher = makeInput(3, Text::tr("Pregador"), InputKind::Title, Text::tr("Título · lower third"));
    preacher.slide = {Text::tr("[NOME DO PREGADOR]"), Text::tr("[Tema da mensagem]")};
    project.inputs = {pulpit, wide, preacher,
                      makeInput(4, Text::tr("Logo da igreja"), InputKind::Image, Text::tr("Imagem"))};
    project.audioChannels = {master(), microphone(Text::tr("Mesa de som"))};
    project.program = 1;
    project.preview = 2;
    return project;
}

Project simpleStream()
{
    Project project;
    project.name = Text::tr("Transmissão simples");
    project.inputs = {makeInput(1, Text::tr("Câmera"), InputKind::Camera, Text::tr("Câmera · padrão do sistema"),
                                {{QStringLiteral("device"), DefaultDevice}}),
                      makeInput(2, Text::tr("Vinheta de abertura"), InputKind::Video, Text::tr("Vídeo"))};
    project.audioChannels = {master(), microphone(Text::tr("Microfone"))};
    project.program = 1;
    project.preview = 2;
    return project;
}

} // namespace

QList<ProjectTemplate> all()
{
    return {
        {QStringLiteral("empty"), Text::tr("Novo preset vazio"), Text::tr("1080p30, sem inputs."), {}},
        {QStringLiteral("twoCameras"), Text::tr("Evento com 2 câmeras"),
         Text::tr("Púlpito e geral, mesa de som, logo e lower third do pregador."),
         {Text::tr("2 câmeras"), Text::tr("Áudio da mesa"), Text::tr("Lower third")}},
        {QStringLiteral("simpleStream"), Text::tr("Transmissão simples"),
         Text::tr("Uma câmera e um vídeo de abertura. Bom para começar."), {Text::tr("1 câmera"), Text::tr("Vinheta")}},
        {QStringLiteral("sample"), Text::tr("Exemplo: evento de domingo"),
         Text::tr("O projeto de demonstração, com abas, títulos, lista e slides para explorar."),
         {Text::tr("3 câmeras"), Text::tr("Abas"), Text::tr("Exemplo")}},
    };
}

Project create(const QString &key)
{
    if (key == QLatin1String("twoCameras"))
        return twoCameras();
    if (key == QLatin1String("simpleStream"))
        return simpleStream();
    if (key == QLatin1String("sample"))
        return makeDemoProject();
    return empty();
}

} // namespace ProjectTemplates
} // namespace take
