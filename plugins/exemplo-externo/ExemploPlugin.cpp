#include "ExemploPlugin.h"

#include "CounterFrame.h"
#include "ExemploIds.h"

#include <QCoreApplication>

namespace exemplo {

namespace {

QString text(const char *source)
{
    return QCoreApplication::translate("ExemploPlugin", source);
}

} // namespace

take::plugin::Manifest ExemploPlugin::manifest() const
{
    take::plugin::Manifest manifest;
    manifest.id = PluginId;
    manifest.name = QStringLiteral("Exemplo externo");
    manifest.version = QStringLiteral("1.0.0");
    manifest.vendor = QStringLiteral("Take");
    manifest.description = text("Contador de exemplo em processo separado.");
    return manifest;
}

void ExemploPlugin::activate(take::plugin::PluginHost &host)
{
    m_host = &host;
    registerAll();
}

void ExemploPlugin::deactivate()
{
    m_host = nullptr;
}

bool ExemploPlugin::runAction(const QString &actionId, take::InputId)
{
    if (actionId == CountAction)
        return count();
    if (actionId == CrashAction)
        QCoreApplication::exit(CrashExitCode);
    return false;
}

void ExemploPlugin::registerAll()
{
    take::plugin::InputType type;
    type.typeId = CounterType;
    type.name = text("Contador de exemplo");
    type.category = QStringLiteral("Plugins");
    type.hint = text("Mostra um quadro que muda de cor a cada contagem.");
    type.cardActions = {CountAction};
    m_host->registerInputType(type);
    m_host->registerAction({CountAction, text("Exemplo › Contar"), QStringLiteral("next")});
    m_host->registerAction({CrashAction, text("Exemplo › Simular queda"), QStringLiteral("stop")});
}

bool ExemploPlugin::count()
{
    if (!m_host)
        return false;
    ++m_count;
    const QString frame = CounterFrame(m_host->storagePath()).write(m_count);
    showOnInputs(frame);
    m_host->publishEvent(CountedEvent, {{QStringLiteral("count"), m_count}});
    return true;
}

void ExemploPlugin::showOnInputs(const QString &frame)
{
    const QString status = text("Contagem: %1").arg(m_count);
    for (const take::plugin::InputRef &input : m_host->inputs()) {
        if (input.typeId != CounterType)
            continue;
        if (!frame.isEmpty())
            m_host->setInputFrame(input.id, frame);
        m_host->setInputStatus(input.id, status);
        m_host->setInputState(input.id, {{QStringLiteral("count"), m_count}});
    }
}

} // namespace exemplo
