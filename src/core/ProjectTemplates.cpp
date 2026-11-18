#include "ProjectTemplates.h"

#include "DemoProject.h"

#include <QCoreApplication>

#include <utility>

namespace take {
namespace ProjectTemplates {

namespace {

QString tr(const char *text)
{
    return QCoreApplication::translate("ProjectTemplates", text);
}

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
    channel.name = tr("Master");
    channel.busB = true;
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
    project.name = tr("Novo preset");
    project.audioChannels = {master()};
    return project;
}

Project twoCameras()
{
    Project project;
    project.name = tr("Evento com 2 câmeras");
    const QString cameras = QStringLiteral("cameras");
    project.groups = {{cameras, tr("Câmeras"), QColor(0x4F, 0x8B, 0xFF)}};
    Input pulpit = makeInput(1, tr("Câmera Púlpito"), InputKind::Camera, tr("Câmera · padrão do sistema"),
                             {{QStringLiteral("device"), DefaultDevice}});
    pulpit.groups = {cameras};
    Input wide = makeInput(2, tr("Câmera Geral"), InputKind::Camera, tr("Câmera"));
    wide.groups = {cameras};
    Input preacher = makeInput(3, tr("Pregador"), InputKind::Title, tr("Título · lower third"));
    preacher.slide = {tr("[NOME DO PREGADOR]"), tr("[Tema da mensagem]")};
    project.inputs = {pulpit, wide, preacher, makeInput(4, tr("Logo da igreja"), InputKind::Image, tr("Imagem"))};
    project.audioChannels = {master(), microphone(tr("Mesa de som"))};
    project.program = 1;
    project.preview = 2;
    return project;
}

Project simpleStream()
{
    Project project;
    project.name = tr("Transmissão simples");
    project.inputs = {makeInput(1, tr("Câmera"), InputKind::Camera, tr("Câmera · padrão do sistema"),
                                {{QStringLiteral("device"), DefaultDevice}}),
                      makeInput(2, tr("Vinheta de abertura"), InputKind::Video, tr("Vídeo"))};
    project.audioChannels = {master(), microphone(tr("Microfone"))};
    project.program = 1;
    project.preview = 2;
    return project;
}

} // namespace

QList<ProjectTemplate> all()
{
    return {
        {QStringLiteral("empty"), tr("Novo preset vazio"), tr("1080p30, sem inputs."), {}},
        {QStringLiteral("twoCameras"), tr("Evento com 2 câmeras"),
         tr("Púlpito e geral, mesa de som, logo e lower third do pregador."),
         {tr("2 câmeras"), tr("Áudio da mesa"), tr("Lower third")}},
        {QStringLiteral("simpleStream"), tr("Transmissão simples"),
         tr("Uma câmera e um vídeo de abertura. Bom para começar."), {tr("1 câmera"), tr("Vinheta")}},
        {QStringLiteral("sample"), tr("Exemplo: evento de domingo"),
         tr("O projeto de demonstração, com abas, títulos, lista e slides para explorar."),
         {tr("3 câmeras"), tr("Abas"), tr("Exemplo")}},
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
