#include "PresetLinkController.h"

#include "Logging.h"
#include "OpenLink.h"
#include "PresetsController.h"

#include <utility>

namespace fourclip {

namespace {

// Nomes vindos de uma URL e de um arquivo podem diferir só na forma dos acentos (NFC x NFD).
QString comparable(const QString &name)
{
    return name.trimmed().normalized(QString::NormalizationForm_C).toCaseFolded();
}

} // namespace

PresetLinkController::PresetLinkController(Parts parts, QObject *parent)
    : QObject(parent)
    , m_presets(parts.presets)
    , m_onAir(std::move(parts.onAir))
{
    Q_ASSERT(m_presets && m_onAir);
}

PresetLinkController::Outcome PresetLinkController::open(const QUrl &url)
{
    const OpenLink link = OpenLink::parse(url);
    if (!link.recognized) {
        qCWarning(lcApp) << "Link ignorado: não é fourclip://open nem fourclip://show";
        return Outcome::Ignored;
    }
    emit activationRequested();
    if (link.showOnly)
        return Outcome::Shown;
    return link.preset.isEmpty() ? showPresets() : openNamed(link.preset);
}

QString PresetLinkController::pathForName(const QString &name) const
{
    const QString wanted = comparable(name);
    if (wanted.isEmpty())
        return {};
    const QVariantList recent = m_presets->recent();
    for (const QVariant &entry : recent) {
        const QVariantMap preset = entry.toMap();
        if (comparable(preset.value(QStringLiteral("name")).toString()) == wanted)
            return preset.value(QStringLiteral("path")).toString();
    }
    return {};
}

PresetLinkController::Outcome PresetLinkController::openNamed(const QString &name)
{
    const QString path = pathForName(name);
    if (path.isEmpty())
        return showPresets();
    if (path == m_presets->currentPath())
        return Outcome::AlreadyOpen;
    if (m_onAir()) {
        emit refused(tr("O 4clip está no ar: o link não trocou o preset para “%1”. Para trocar, abra-o pela "
                        "tela de presets.")
                         .arg(name));
        return Outcome::KeptOnAir;
    }
    // Mesma troca da tela de presets; se o arquivo não abre, o erro aparece e a tela também.
    if (!m_presets->openPreset(path))
        return showPresets();
    qCInfo(lcApp) << "Preset aberto por link:" << path;
    emit presetOpened(path);
    return Outcome::Opened;
}

PresetLinkController::Outcome PresetLinkController::showPresets()
{
    emit presetsRequested();
    return Outcome::ShowPresets;
}

} // namespace fourclip
