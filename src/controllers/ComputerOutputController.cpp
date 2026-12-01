#include "ComputerOutputController.h"

#include "AudioSettingsController.h"
#include "Logging.h"

#include <QMediaDevices>
#include <QSettings>

#include <algorithm>

namespace fourclip {

namespace {

const QString EnabledKey = QStringLiteral("audio/computerOutput/enabled");
const QString DeviceKey = QStringLiteral("audio/computerOutput/device");

} // namespace

ComputerOutputController::ComputerOutputController(Parts parts, QObject *parent)
    : QObject(parent)
    , m_engine(parts.engine)
    , m_audio(parts.audio)
    , m_settings(parts.settings)
    , m_defaultOutput(std::move(parts.defaultOutput))
{
    Q_ASSERT(parts.engine && parts.audio && parts.settings && m_defaultOutput);
    m_decided = m_settings->contains(EnabledKey);
    m_enabled = m_settings->value(EnabledKey, false).toBool();
    m_device = m_settings->value(DeviceKey).toString();
    m_outputs = m_engine->audioOutputDevices();
    m_default = m_defaultOutput();
    // Fones trocados nas Configurações: esta saída pode ter de calar (ou voltar).
    connect(parts.audio, &AudioSettingsController::changed, this, [this] {
        send();
        emit changed();
    });
    // Enumerar saídas (WASAPI) na thread da interface a cada 3 s trava o Windows. O Qt avisa
    // quando a lista muda; o timer só olha a padrão do sistema, que é uma leitura em cache.
    auto *system = new QMediaDevices(this);
    connect(system, &QMediaDevices::audioOutputsChanged, this, &ComputerOutputController::check);
    m_timer.setInterval(CheckIntervalMs);
    connect(&m_timer, &QTimer::timeout, this, &ComputerOutputController::watchDefault);
    m_timer.start();
}

QString ComputerOutputController::playingOn() const
{
    return nameOf(resolvedDevice());
}

QString ComputerOutputController::defaultName() const
{
    return m_default.name.isEmpty() ? nameOf(m_default.id) : m_default.name;
}

bool ComputerOutputController::sharedWithHeadphones() const
{
    const QString wanted = !m_device.isEmpty() && hasOutput(m_device) ? m_device : m_default.id;
    return m_enabled && !wanted.isEmpty() && m_audio->settings().headphonesDevice == wanted;
}

void ComputerOutputController::setEnabled(bool on)
{
    m_decided = true;
    if (m_enabled == on)
        return save();
    m_enabled = on;
    save();
    send();
    emit changed();
}

void ComputerOutputController::setDevice(const QString &device)
{
    if (m_device == device)
        return;
    m_device = device;
    save();
    send();
    emit changed();
}

void ComputerOutputController::projectOpened(bool hasDeskOrMicrophone)
{
    if (!m_decided) {
        // Primeira vez neste computador: liga, para quem usa um computador só ouvir o que toca.
        m_decided = true;
        m_enabled = available();
        save();
        if (m_enabled && hasDeskOrMicrophone)
            emit noticeRaised(tr("O som do 4clip toca em %1. Se a igreja já ouve pela mesa, ou se um microfone "
                                 "estiver perto dessa saída, desligue em Aqui, no Master.")
                                  .arg(playingOn()));
        else if (m_enabled)
            emit noticeRaised(tr("O som dos vídeos e músicas toca em %1. Se a igreja já ouve o 4clip por outro "
                                 "caminho (mesa, HDMI), desligue em Aqui, no Master.")
                                  .arg(playingOn()));
        emit changed();
    }
    send();
}

QString ComputerOutputController::resolvedDevice() const
{
    if (!m_enabled || sharedWithHeadphones())
        return {};
    return !m_device.isEmpty() && hasOutput(m_device) ? m_device : m_default.id;
}

void ComputerOutputController::watchDefault()
{
    const DeviceInfo next = m_defaultOutput();
    if (next.id == m_default.id && next.name == m_default.name)
        return;
    check();
}

// O sistema avisa pelo Qt quando uma saída sai (audioOutputsChanged). check() também roda quando
// a padrão muda e quando o teste pede.
void ComputerOutputController::check()
{
    const QString before = resolvedDevice();
    const bool chosenWasPresent = !m_device.isEmpty() && hasOutput(m_device);
    m_outputs = m_engine->audioOutputDevices();
    m_default = m_defaultOutput();
    const QString after = resolvedDevice();
    if (before == after)
        return;
    if (chosenWasPresent && !hasOutput(m_device))
        emit noticeRaised(tr("%1 foi desconectado. O som do computador voltou à saída padrão.").arg(nameOf(m_device)));
    else if (!after.isEmpty())
        emit noticeRaised(tr("Som do computador agora em %1.").arg(playingOn()));
    qCInfo(lcApp) << "Som neste computador:" << before << "→" << after;
    send();
    emit changed();
}

void ComputerOutputController::send()
{
    const QString device = resolvedDevice();
    QList<AudioOutputRoute> routes;
    if (!device.isEmpty())
        routes.append({AudioMixes::Master, device});
    m_audio->setExtraRoutes(routes);
}

void ComputerOutputController::save()
{
    m_settings->setValue(EnabledKey, m_enabled);
    m_settings->setValue(DeviceKey, m_device);
}

QString ComputerOutputController::nameOf(const QString &id) const
{
    if (id == m_default.id && !m_default.name.isEmpty())
        return m_default.name;
    const auto found = std::find_if(m_outputs.cbegin(), m_outputs.cend(), [&](const DeviceInfo &d) { return d.id == id; });
    return found != m_outputs.cend() ? found->name : id;
}

bool ComputerOutputController::hasOutput(const QString &id) const
{
    return std::any_of(m_outputs.cbegin(), m_outputs.cend(), [&](const DeviceInfo &d) { return d.id == id; });
}

} // namespace fourclip
