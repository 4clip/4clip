#include "ExemploPlugin.h"

#include "CounterFrame.h"
#include "ExemploIds.h"
#include "PluginEnvironment.h"

#include <QCoreApplication>

namespace exemplo {

namespace {

QString text(const char *source)
{
    return QCoreApplication::translate("ExemploPlugin", source);
}

} // namespace

airo::plugin::Manifest ExemploPlugin::manifest() const
{
    airo::plugin::Manifest manifest;
    manifest.id = PluginId;
    manifest.name = QStringLiteral("Exemplo externo");
    manifest.version = QStringLiteral("1.0.0");
    manifest.vendor = QStringLiteral("Airo");
    manifest.description = text("Contador de exemplo em processo separado.");
    return manifest;
}

void ExemploPlugin::activate(airo::plugin::PluginHost &host)
{
    m_host = &host;
    m_paged.clear();
    // "Zerar" na página de configuração (réplica no Airo) chega aqui como chamada a reset().
    QObject::connect(&m_counter, &CounterController::countChanged, &m_counter, [this] {
        if (m_counter.count() == 0 && m_host)
            showOnInputs(CounterFrame(m_host->storagePath()).write(0));
    });
    registerAll();
    openPage();
}

void ExemploPlugin::deactivate()
{
    m_counter.disconnect(&m_counter);
    m_host = nullptr;
}

void ExemploPlugin::inputsChanged()
{
    showPageOnNewInputs();
}

bool ExemploPlugin::runAction(const QString &actionId, airo::InputId)
{
    if (actionId == CountAction)
        return count();
    if (actionId == CrashAction)
        QCoreApplication::exit(CrashExitCode);
    return false;
}

// O controlador antes das telas: as telas do pacote o recebem como `controller`.
void ExemploPlugin::registerAll()
{
    m_host->registerController(&m_counter);
    m_host->registerSettingsPage(QUrl(SettingsQml));
    airo::plugin::InputType type;
    type.typeId = CounterType;
    type.name = text("Contador de exemplo");
    type.category = QStringLiteral("Plugins");
    type.hint = text("Mostra um quadro que muda de cor a cada contagem.");
    type.tabQml = QUrl(TabQml);
    type.cardActions = {CountAction};
    type.nextAction = CountAction; // → no teclado e NextItem na API contam
    m_host->registerInputType(type);
    m_host->registerAction({CountAction, text("Exemplo › Contar"), QStringLiteral("next")});
    m_host->registerAction({CrashAction, text("Exemplo › Simular queda"), QStringLiteral("stop")});
}

// Só com o motor que desenha páginas e a porta que o Airo reservou (permissão "localServer").
void ExemploPlugin::openPage()
{
    if (m_host->showsWebPages() && m_page.listen(airo::plugin::sdk::localServerPort()))
        showPageOnNewInputs();
}

bool ExemploPlugin::count()
{
    if (!m_host)
        return false;
    m_counter.increment();
    m_page.setCount(m_counter.count());
    const QString frame = CounterFrame(m_host->storagePath()).write(m_counter.count());
    showOnInputs(frame);
    m_host->publishEvent(CountedEvent, {{QStringLiteral("count"), m_counter.count()}});
    return true;
}

void ExemploPlugin::showOnInputs(const QString &frame)
{
    m_page.setCount(m_counter.count());
    const QString status = text("Contagem: %1").arg(m_counter.count());
    for (const airo::plugin::InputRef &input : m_host->inputs()) {
        if (input.typeId != CounterType)
            continue;
        if (!frame.isEmpty())
            m_host->setInputFrame(input.id, frame);
        m_host->setInputStatus(input.id, status);
        m_host->setInputState(input.id, {{QStringLiteral("count"), m_counter.count()}});
    }
}

// A página vai uma vez por input (mandar de novo recarregaria a fonte); o número muda nela mesma.
void ExemploPlugin::showPageOnNewInputs()
{
    airo::plugin::WebPage page; // 1920×1080 transparente: o número fica por cima do que estiver atrás
    page.url = m_page.url();
    if (!m_host || page.url.isEmpty())
        return;
    for (const airo::plugin::InputRef &input : m_host->inputs()) {
        if (input.typeId == CounterType && !m_paged.contains(input.id) && m_host->setInputWebPage(input.id, page))
            m_paged.insert(input.id);
    }
}

} // namespace exemplo
