#include "DemoProject.h"

#include <initializer_list>
#include <utility>

namespace fourclip {

namespace {

// Conteúdo do usuário (nomes de inputs, abas, canais) não passa por tradução:
// num preset real ele vem do arquivo exatamente como o operador digitou.
QString u8(const char *text)
{
    return QString::fromUtf8(text);
}

Input makeInput(InputId id, const char *name, InputKind::Value kind, const char *detail, QStringList groups,
                SlideContent slide = {}, bool muted = false)
{
    Input input;
    input.id = id;
    input.name = u8(name);
    input.kind = kind;
    input.audio.mode = InputAudio::defaultModeFor(kind);
    input.detail = u8(detail);
    input.slide = std::move(slide);
    input.groups = std::move(groups);
    input.muted = muted;
    return input;
}

Input withSettings(Input input, QVariantMap settings)
{
    input.settings = std::move(settings);
    return input;
}

// Master e os buses pedidos (mixagens 1–5). Os buses começam desligados no exemplo.
AudioMixes::Mask masterAnd(std::initializer_list<int> buses)
{
    AudioMixes::Mask mask = AudioMixes::MasterOnly;
    for (int mix : buses)
        mask |= AudioMixes::bit(mix);
    return mask;
}

} // namespace

Project makeDemoProject()
{
    Project project;
    project.name = u8("Evento de domingo");
    project.format = {1920, 1080, 30.0};

    project.groups = {
        {QStringLiteral("cameras"), u8("Câmeras"), QColor(0x4F, 0x8B, 0xFF)},
        {QStringLiteral("louvor"), u8("Louvor"), QColor(0x8B, 0x5C, 0xF6)},
        {QStringLiteral("palavra"), u8("Palavra"), QColor(0xF5, 0x9E, 0x0B)},
        {QStringLiteral("avisos"), u8("Avisos"), QColor(0x14, 0xB8, 0xA6)},
    };

    const QString cameras = QStringLiteral("cameras");
    const QString louvor = QStringLiteral("louvor");
    const QString palavra = QStringLiteral("palavra");
    const QString avisos = QStringLiteral("avisos");

    project.inputs = {
        withSettings(makeInput(1, "Câmera Púlpito", InputKind::Camera, "Câmera · padrão do sistema", {cameras, palavra}),
                     {{QStringLiteral("device"), QStringLiteral("default")}}),
        makeInput(2, "Câmera Geral", InputKind::Camera, "Câmera · SDI 1", {cameras}),
        makeInput(3, "Câmera Coral", InputKind::Camera, "Câmera · SDI 2", {cameras, louvor}),
        makeInput(4, "Boas-vindas", InputKind::Title, "Título · abertura", {louvor},
                  {u8("EVENTO DE DOMINGO"), u8("Seja bem-vindo")}),
        makeInput(5, "Pregador", InputKind::Title, "Título · lower third", {palavra},
                  {u8("[NOME DO PREGADOR]"), u8("[Tema da mensagem]"), SlideLayout::LowerThird}),
        makeInput(6, "Vinheta de abertura", InputKind::Video, "Vídeo · 00:18", {louvor}, {}, true),
        makeInput(7, "Avisos da semana", InputKind::List, "Lista · 6 itens", {avisos}),
        makeInput(8, "Slides do evento", InputKind::Slides, "PDF · 12 páginas", {palavra, avisos}),
        makeInput(9, "Logo da igreja", InputKind::Image, "Imagem · PNG", {louvor, avisos}),
    };

    project.audioChannels = {
        {u8("Master"), -4.2, false, AudioMixes::MasterOnly, {}, true},
        {u8("Mic Púlpito"), -6.0, false, masterAnd({1}), QStringLiteral("default")},
        {u8("Mic Coral"), -9.5, false, masterAnd({1, 2}), {}},
        {u8("Mesa banda"), -7.1, false, masterAnd({1, 2}), {}},
    };

    project.program = 1;
    project.preview = 4;
    project.overlays = {NoInput, 9, NoInput}; // logo no canto; o Pregador entra como overlay pelo operador

    return project;
}

} // namespace fourclip
