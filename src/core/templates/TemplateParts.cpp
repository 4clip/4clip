#include "TemplateParts.h"

#include "TemplateText.h"

#include <utility>

namespace fourclip {
namespace TemplateParts {

namespace {

Input makeInput(InputId id, const QString &name, InputKind::Value kind, const QString &detail)
{
    Input input;
    input.id = id;
    input.name = name;
    input.kind = kind;
    input.audio.mode = InputAudio::defaultModeFor(kind);
    input.detail = detail;
    return input;
}

Input inGroups(Input input, QStringList groups)
{
    input.groups = std::move(groups);
    return input;
}

Input withSlide(Input input, SlideContent slide)
{
    input.slide = std::move(slide);
    return input;
}

} // namespace

Input systemCamera(InputId id, const QString &name, QStringList groups)
{
    Input input = makeInput(id, name, InputKind::Camera, TemplateText::tr("Câmera · padrão do sistema"));
    input.settings = {{QStringLiteral("device"), DefaultDevice}};
    return inGroups(std::move(input), std::move(groups));
}

Input camera(InputId id, const QString &name, QStringList groups)
{
    return inGroups(makeInput(id, name, InputKind::Camera, TemplateText::tr("Câmera · escolha o aparelho")),
                    std::move(groups));
}

Input title(InputId id, const QString &name, SlideContent slide, QStringList groups)
{
    const Input input = makeInput(id, name, InputKind::Title, TemplateText::tr("Título"));
    return inGroups(withSlide(input, std::move(slide)), std::move(groups));
}

Input lowerThird(InputId id, const QString &name, SlideContent slide, QStringList groups)
{
    const Input input = makeInput(id, name, InputKind::Title, TemplateText::tr("Título · lower third"));
    slide.layout = SlideLayout::LowerThird;
    return inGroups(withSlide(input, std::move(slide)), std::move(groups));
}

Input video(InputId id, const QString &name, QStringList groups)
{
    return inGroups(makeInput(id, name, InputKind::Video, TemplateText::tr("Vídeo")), std::move(groups));
}

Input image(InputId id, const QString &name, QStringList groups)
{
    return inGroups(makeInput(id, name, InputKind::Image, TemplateText::tr("Imagem")), std::move(groups));
}

Input slides(InputId id, const QString &name, QStringList groups)
{
    return inGroups(makeInput(id, name, InputKind::Slides, TemplateText::tr("Slides")), std::move(groups));
}

AudioChannel master()
{
    AudioChannel channel;
    channel.name = TemplateText::tr("Master");
    channel.master = true;
    return channel;
}

AudioChannel microphone(const QString &name, const QString &device, AudioMixes::Mask mixes)
{
    AudioChannel channel;
    channel.name = name;
    channel.device = device;
    channel.mixes = mixes;
    return channel;
}

Rundown rundown(const QList<RundownBlockPlan> &blocks)
{
    Rundown result;
    for (const RundownBlockPlan &plan : blocks) {
        const RundownBlockId block = result.nextBlockId();
        result.blocks.append({block, plan.name, false, NoFixedMinute});
        for (InputId input : plan.inputs)
            result.items.append({result.nextItemId(), input, Rundown::DefaultPlannedMs, block, {}});
    }
    return result;
}

void sendProgramTo(OutputSettings &outputs, OutputDestination::Kind destination)
{
    for (ExternalOutput &output : outputs.outputs) {
        if (output.destination.kind == destination)
            output.source = OutputSource::program();
    }
}

} // namespace TemplateParts
} // namespace fourclip
