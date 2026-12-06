#include "PluginContext.h"

#include "Engine.h"
#include "InputModel.h"
#include "Logging.h"
#include "PluginEventRules.h"
#include "PluginInput.h"
#include "SecretStore.h"

#include <QDir>
#include <QRegularExpression>

#include <algorithm>
#include <utility>

namespace fourclip {

namespace {

template<typename Item>
void replaceOrAppend(QList<Item> &list, const Item &item, const QString &(*key)(const Item &))
{
    const auto it = std::find_if(list.begin(), list.end(), [&](const Item &other) { return key(other) == key(item); });
    if (it != list.end())
        *it = item;
    else
        list.append(item);
}

const QString &typeKey(const plugin::InputType &type)
{
    return type.typeId;
}

const QString &actionKey(const plugin::Action &action)
{
    return action.id;
}

} // namespace

PluginContext::PluginContext(const QString &pluginId, Services services)
    : m_pluginId(pluginId)
    , m_services(std::move(services))
{
    Q_ASSERT(m_services.inputs && m_services.engine);
}

void PluginContext::registerInputType(const plugin::InputType &type)
{
    replaceOrAppend(m_types, type, &typeKey);
    if (m_services.registrationChanged)
        m_services.registrationChanged();
}

void PluginContext::registerAction(const plugin::Action &action)
{
    replaceOrAppend(m_actions, action, &actionKey);
    if (m_services.registrationChanged)
        m_services.registrationChanged();
}

void PluginContext::registerSettingsPage(const QUrl &qml)
{
    m_settingsPage = qml;
    if (m_services.registrationChanged)
        m_services.registrationChanged();
}

void PluginContext::registerWindow(const QUrl &qml)
{
    m_window = qml;
    if (m_services.registrationChanged)
        m_services.registrationChanged();
}

void PluginContext::registerController(QObject *controller)
{
    m_controller = controller;
    // O de um plugin em processo separado chega depois das páginas (réplica): as telas recarregam.
    if (m_services.registrationChanged)
        m_services.registrationChanged();
}

QString PluginContext::storagePath() const
{
    const QString path = QDir(m_services.storageRoot).filePath(m_pluginId);
    QDir().mkpath(path);
    return path;
}

QString PluginContext::readSecret(const QString &key) const
{
    return m_services.secrets ? m_services.secrets->read(secretKey(key)) : QString();
}

bool PluginContext::writeSecret(const QString &key, const QString &value)
{
    return m_services.secrets && m_services.secrets->write(secretKey(key), value);
}

void PluginContext::removeSecret(const QString &key)
{
    if (m_services.secrets)
        m_services.secrets->remove(secretKey(key));
}

QList<plugin::InputRef> PluginContext::inputs() const
{
    QList<plugin::InputRef> result;
    for (const Input &input : m_services.inputs->inputs()) {
        if (PluginInput::isPlugin(input, m_pluginId))
            result.append({input.id, input.name, PluginInput::typeOf(input), PluginInput::stateOf(input)});
    }
    return result;
}

void PluginContext::setInputState(InputId input, const QVariantMap &state)
{
    const Input *found = m_services.inputs->find(input);
    if (!found || !PluginInput::isPlugin(*found, m_pluginId) || PluginInput::stateOf(*found) == state)
        return;
    Input changed = *found;
    PluginInput::setState(changed, state);
    m_services.inputs->replace(changed); // só o preset: o motor não precisa recriar a fonte
}

void PluginContext::setInputFrame(InputId input, const QString &imageFile)
{
    if (!owns(input))
        return;
    m_services.inputs->setFrame(input, imageFile);
    m_services.engine->setInputFrame(input, imageFile);
}

bool PluginContext::acceptsFrameImages() const
{
    return m_services.engine->supportsFrameImages();
}

void PluginContext::setInputFrameImage(InputId input, const QImage &image)
{
    if (owns(input) && acceptsFrameImages())
        m_services.engine->setInputFrameImage(input, image);
}

QSize PluginContext::frameSize() const
{
    const QSize size = m_services.frameSize ? m_services.frameSize() : QSize();
    return size.isValid() && !size.isEmpty() ? size : plugin::PluginHost::frameSize();
}

bool PluginContext::showsWebPages() const
{
    return m_services.engine->supportsWebPages();
}

// Só uma página deste computador (http em 127.0.0.1, porta explícita), com a permissão
// "localServer" no manifesto: nada de página da internet no lugar de um quadro de plugin. A
// porta não é conferida aqui: os plugins internos rodam no processo do 4clip (código de
// confiança); os de processo separado passam antes pelo HostBridge, que só aceita a porta que o
// 4clip reservou para o processo (BridgeRules::webPage).
bool PluginContext::isLocalPage(const QUrl &url) const
{
    return m_permissions.contains(QStringLiteral("localServer")) && url.scheme() == QLatin1String("http")
        && url.host() == QLatin1String("127.0.0.1") && url.port() > 0;
}

bool PluginContext::setInputWebPage(InputId input, const plugin::WebPage &page)
{
    const bool clearing = page.url.isEmpty();
    if (!owns(input) || !showsWebPages() || (!clearing && !isLocalPage(page.url))) {
        qCWarning(lcApp) << "Página de plugin recusada:" << m_pluginId << input << page.url.toString(QUrl::RemoveQuery);
        return false;
    }
    BrowserSource source;
    source.url = clearing ? QString() : page.url.toString();
    source.size = page.size.isValid() ? page.size.boundedTo({BrowserSource::MaxSide, BrowserSource::MaxSide})
                                            .expandedTo({BrowserSource::MinSide, BrowserSource::MinSide})
                                      : BrowserSource::DefaultSize;
    source.transparent = page.transparent;
    m_webPageInputs.removeAll(input);
    if (!clearing)
        m_webPageInputs.append(input);
    m_services.engine->setInputWebPage(input, source);
    return true;
}

void PluginContext::setDraftFrame(int draft, const QString &imageFile)
{
    if (m_services.draftFrame)
        m_services.draftFrame(m_pluginId, draft, imageFile);
}

void PluginContext::setInputStatus(InputId input, const QString &status)
{
    if (owns(input))
        m_services.inputs->setPluginStatus(input, status);
}

// Nos mesmos papéis da posição de Lista e Slides (InputModel::setSequencePosition): a barra sob
// os monitores (MediaController) lê dali.
void PluginContext::setInputPosition(InputId input, int index, int count)
{
    if (owns(input))
        m_services.inputs->setSequencePosition(input, count > 0 ? index : -1, std::max(count, 0));
}

QList<InputId> PluginContext::inputsOnAir() const
{
    return m_services.onAir ? ownInputs(m_services.onAir()) : QList<InputId>();
}

QList<InputId> PluginContext::inputsLive() const
{
    return m_services.live ? ownInputs(m_services.live()) : QList<InputId>();
}

// Só os inputs deste plugin, sem repetir, na ordem dada.
QList<InputId> PluginContext::ownInputs(const QList<InputId> &inputs) const
{
    QList<InputId> result;
    for (InputId input : inputs) {
        if (owns(input) && !result.contains(input))
            result.append(input);
    }
    return result;
}

bool PluginContext::publishEvent(const QString &name, const QVariantMap &data)
{
    const bool declared = std::any_of(m_events.cbegin(), m_events.cend(),
                                      [&](const plugin::Event &event) { return event.name == name; });
    const std::optional<QJsonObject> json = declared ? PluginEventRules::toJson(data) : std::nullopt;
    if (!json) {
        qCWarning(lcApp) << "Evento de plugin recusado:" << m_pluginId << name
                         << (declared ? "dado que não vira JSON" : "não declarado");
        return false;
    }
    return m_services.publish && m_services.publish(m_pluginId, name, *json);
}

bool PluginContext::publishState(const QString &key, const QVariantMap &state)
{
    static const QRegularExpression ValidKey(QStringLiteral("^[a-z][A-Za-z0-9]{0,31}$"));
    const bool reserved = m_services.isReservedStateKey && m_services.isReservedStateKey(key);
    const std::optional<QJsonObject> json = PluginEventRules::toJson(state);
    if (!ValidKey.match(key).hasMatch() || reserved || !json) {
        qCWarning(lcApp) << "Estado de plugin recusado:" << m_pluginId << key;
        return false;
    }
    if (m_states.value(key) == *json && (m_states.contains(key) || json->isEmpty()))
        return true;
    if (json->isEmpty())
        m_states.remove(key);
    else
        m_states.insert(key, *json);
    if (m_services.stateChanged)
        m_services.stateChanged();
    return true;
}

void PluginContext::setEvents(const QList<plugin::Event> &events)
{
    m_events = PluginEventRules::validEvents(events, m_services.isReservedEvent);
}

const plugin::InputType *PluginContext::typeOf(InputId input) const
{
    const Input *found = m_services.inputs->find(input);
    if (!found || !PluginInput::isPlugin(*found, m_pluginId))
        return nullptr;
    const QString typeId = PluginInput::typeOf(*found);
    const auto it = std::find_if(m_types.cbegin(), m_types.cend(),
                                 [&](const plugin::InputType &type) { return type.typeId == typeId; });
    return it != m_types.cend() ? &*it : nullptr;
}

bool PluginContext::owns(InputId input) const
{
    const Input *found = m_services.inputs->find(input);
    return found && PluginInput::isPlugin(*found, m_pluginId);
}

void PluginContext::clearRegistrations()
{
    m_types.clear();
    m_actions.clear();
    m_settingsPage.clear();
    m_window.clear();
    m_controller.clear();
    m_events.clear();
    m_states.clear();
    // Desativado, o plugin não serve mais as páginas: os inputs voltam ao último quadro (o
    // plugin manda o quadro também com página). Id que já é de outro plugin (outro preset) fica.
    for (InputId input : std::exchange(m_webPageInputs, {})) {
        if (owns(input))
            m_services.engine->setInputWebPage(input, {});
    }
}

QString PluginContext::secretKey(const QString &key) const
{
    return QStringLiteral("plugin/%1/%2").arg(m_pluginId, key);
}

} // namespace fourclip
