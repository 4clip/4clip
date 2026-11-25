#include "ObsNdiOutputs.h"

#include "Logging.h"
#include "ObsNdiOutput.h"

#include <QCoreApplication>

#include <utility>

namespace fourclip {

ObsNdiOutputs::ObsNdiOutputs(Context context)
    : m_context(std::move(context))
{
}

ObsNdiOutputs::~ObsNdiOutputs() = default;

void ObsNdiOutputs::start(int slot, const EngineOutputRequest &request)
{
    if (!validSlot(slot))
        return;
    QString error;
    obs_source_t *scene = m_context.scenes(request.source);
    ObsNdiOutput *output = ensureOutput(slot, request, &error);
    if (output && request.source.kind == DisplayTarget::Kind::Input && !scene)
        error = QCoreApplication::translate("ObsEngine", "o input não existe no motor");
    else if (output)
        output->show(request.source, scene, &error);
    if (!error.isEmpty()) {
        fail(slot, error);
        return;
    }
    qCInfo(lcOutput) << "Saída" << slot + 1 << "em NDI:" << output->networkName();
    m_context.report(slot, true, QString());
}

// O sender do slot, criado no primeiro start e mantido nas trocas de fonte. Um pedido com outro
// nome refaz o sender.
ObsNdiOutput *ObsNdiOutputs::ensureOutput(int slot, const EngineOutputRequest &request, QString *error)
{
    std::unique_ptr<ObsNdiOutput> &output = m_outputs[std::size_t(slot)];
    if (output && output->name() == request.name)
        return output.get();
    output.reset();
    if (!m_context.api) {
        *error = QCoreApplication::translate("ObsEngine", "o NDI não está pronto neste computador");
        return nullptr;
    }
    output = ObsNdiOutput::create({*m_context.api, m_context.master, m_context.sampleRate}, request.name, error);
    return output.get();
}

void ObsNdiOutputs::fail(int slot, const QString &reason)
{
    m_outputs[std::size_t(slot)].reset();
    qCWarning(lcOutput) << "Saída" << slot + 1 << "em NDI não iniciou:" << reason;
    const QString message = QCoreApplication::translate("ObsEngine", "A saída %1 em NDI não iniciou: %2");
    m_context.report(slot, false, message.arg(slot + 1).arg(reason));
}

void ObsNdiOutputs::stop(int slot)
{
    if (!validSlot(slot))
        return;
    stopSilently(slot);
    m_context.report(slot, false, QString());
}

void ObsNdiOutputs::stopSilently(int slot)
{
    if (m_outputs[std::size_t(slot)])
        qCInfo(lcOutput) << "Saída" << slot + 1 << "em NDI parada";
    m_outputs[std::size_t(slot)].reset();
}

void ObsNdiOutputs::retargetPreview()
{
    for (const std::unique_ptr<ObsNdiOutput> &output : m_outputs) {
        if (output && output->source().kind == DisplayTarget::Kind::Preview)
            output->setScene(m_context.scenes(output->source()));
    }
}

void ObsNdiOutputs::dropInput(InputId input)
{
    for (int slot = 0; slot < ExternalOutputCount; ++slot) {
        const ObsNdiOutput *output = m_outputs[std::size_t(slot)].get();
        if (output && output->source().kind == DisplayTarget::Kind::Input && output->source().input == input)
            stop(slot);
    }
}

void ObsNdiOutputs::releaseScenes(InputId input)
{
    obs_source_t *scene = input == NoInput ? nullptr : m_context.scenes({DisplayTarget::Kind::Input, input});
    for (const std::unique_ptr<ObsNdiOutput> &output : m_outputs) {
        if (output && (input == NoInput || (scene && output->scene() == scene)))
            output->setScene(nullptr);
    }
}

void ObsNdiOutputs::restoreScenes()
{
    for (const std::unique_ptr<ObsNdiOutput> &output : m_outputs) {
        if (output && output->source().kind != DisplayTarget::Kind::Program)
            output->setScene(m_context.scenes(output->source()));
    }
}

void ObsNdiOutputs::suspend()
{
    for (const std::unique_ptr<ObsNdiOutput> &output : m_outputs) {
        if (output)
            output->suspend();
    }
    m_suspended = true;
}

// No formato novo (ou no antigo, se a troca foi recusada). Uma saída que não volta para e avisa.
void ObsNdiOutputs::resume()
{
    if (!m_suspended)
        return;
    m_suspended = false;
    for (int slot = 0; slot < ExternalOutputCount; ++slot) {
        ObsNdiOutput *output = m_outputs[std::size_t(slot)].get();
        QString error;
        if (output && !output->resume(m_context.scenes(output->source()), &error))
            fail(slot, error);
    }
}

QList<InputId> ObsNdiOutputs::inputTargets() const
{
    QList<InputId> inputs;
    for (const std::unique_ptr<ObsNdiOutput> &output : m_outputs) {
        if (output && output->source().kind == DisplayTarget::Kind::Input)
            inputs.append(output->source().input);
    }
    return inputs;
}

} // namespace fourclip
