#include "ReadingOutput.h"

#include "LoadedVersions.h"
#include "PluginHost.h"

#include <QCoreApplication>

namespace fourclip::biblia {

namespace {

// Contexto explícito (QT_TRANSLATE_NOOP): o lupdate grava o mesmo que o translate procura.
QString translated(const char *text)
{
    return QCoreApplication::translate("Biblia", text);
}

} // namespace

ReadingOutput::ReadingOutput(plugin::PluginHost *host, LoadedVersions *versions, const ReadingView &view,
    const QString &framesDir)
    : m_host(host)
    , m_versions(versions)
    , m_view(view)
    , m_output(host, framesDir)
{
    Q_ASSERT(m_host && m_versions);
}

void ReadingOutput::redraw(InputId input, const DisplayStyle &style, const BibleReading &reading)
{
    requestLoad(reading.passage().version);
    const ReadingFrame frame = m_view.frameOf(style, reading);
    m_output.show(input, frame.setting, frame.slide, frame.options);
    m_host->setInputStatus(input, statusOf(style, reading));
}

QString ReadingOutput::statusOf(const DisplayStyle &style, const BibleReading &reading) const
{
    const Passage &passage = reading.passage();
    if (!passage.isValid())
        return translated(QT_TRANSLATE_NOOP("Biblia", "Nenhuma passagem"));
    const PassageText &text = m_view.text();
    if (!text.version(passage.version)) {
        const bool waiting = text.isInstalled(passage.version) && !m_failed.contains(passage.version);
        return waiting ? translated(QT_TRANSLATE_NOOP("Biblia", "Carregando a Bíblia…"))
                       : translated(QT_TRANSLATE_NOOP("Biblia", "Versão %1 não baixada"))
                             .arg(text.abbreviation(passage.version));
    }
    const QList<BibleScreen> screens = m_view.screensFor(style, reading);
    const int index = reading.screenIndex(screens);
    if (index < 0)
        return translated(QT_TRANSLATE_NOOP("Biblia", "Nenhuma passagem"));
    const QString reference = m_view.screenReference(screens.at(index), reading);
    if (!reading.visible())
        return translated(QT_TRANSLATE_NOOP("Biblia", "%1 · oculto")).arg(reference);
    return translated(QT_TRANSLATE_NOOP("Biblia", "%1 · %2/%3"))
        .arg(reference, QString::number(index + 1), QString::number(screens.size()));
}

void ReadingOutput::requestLoad(const QString &versionId)
{
    if (versionId.isEmpty() || m_failed.contains(versionId) || m_versions->get(versionId)
        || !m_view.text().isInstalled(versionId))
        return;
    m_versions->load(versionId); // não faz nada se já está carregando
}

} // namespace fourclip::biblia
