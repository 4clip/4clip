#include "SlideConversionController.h"

#include "InputModel.h"
#include "Logging.h"
#include "SlideCache.h"
#include "SlideConversionRunner.h"
#include "SlideDeck.h"
#include "SlideFiles.h"

#include <QFileInfo>

namespace fourclip {

namespace {

QString slidesFile(const Input &input)
{
    return input.kind == InputKind::Slides ? input.settings.value(QStringLiteral("file")).toString() : QString();
}

} // namespace

SlideConversionController::SlideConversionController(Parts parts, QObject *parent)
    : QObject(parent)
    , m_engine(parts.engine)
    , m_inputs(parts.inputs)
    , m_runner(new SlideConversionRunner(std::move(parts.converters), this))
    , m_timeout(parts.timeout)
    , m_pageSize(std::move(parts.pageSize))
{
    Q_ASSERT(m_inputs);
    connect(m_runner, &SlideConversionRunner::attempting, this, [this](const QString &program) {
        m_program = program;
        emit changed();
    });
    connect(m_runner, &SlideConversionRunner::progress, this, &SlideConversionController::showProgress);
    connect(m_runner, &SlideConversionRunner::finished, this, &SlideConversionController::finish);
    connect(m_inputs, &InputModel::modelReset, this, [this] {
        m_failures.clear(); // preset aberto: tenta de novo o que falhou antes
        convertProjectInputs();
    });
    connect(m_inputs, &InputModel::rowsInserted, this, &SlideConversionController::convertProjectInputs);
    // Posição de mídia e de sequência mudam o tempo todo; só a troca de arquivo interessa.
    connect(m_inputs, &InputModel::dataChanged, this,
        [this](const QModelIndex &, const QModelIndex &, const QList<int> &roles) {
            if (roles.isEmpty() || roles.contains(InputModel::SettingsRole))
                convertProjectInputs();
        });
}

QString SlideConversionController::filePatterns() const
{
    return SlideFiles::filePatterns();
}

bool SlideConversionController::accepts(const QString &file) const
{
    return SlideFiles::accepts(file);
}

void SlideConversionController::watch(const QString &file)
{
    m_watched = file;
    enqueue(file);
    emit changed();
}

void SlideConversionController::cancel()
{
    if (m_running == m_watched)
        m_runner->cancel();
    m_queue.removeAll(m_watched);
    emit changed();
}

void SlideConversionController::retry()
{
    m_failures.remove(m_watched);
    watch(m_watched);
}

bool SlideConversionController::converting() const
{
    return !m_watched.isEmpty() && (m_running == m_watched || m_queue.contains(m_watched));
}

QString SlideConversionController::error() const
{
    const auto failure = m_failures.constFind(m_watched);
    return failure == m_failures.cend() ? QString() : messageFor(m_watched, *failure);
}

int SlideConversionController::pages() const
{
    return converting() ? 0 : SlideDeck::pageCount(m_watched);
}

// Só apresentações sem conversão em dia, sem falha guardada e que ainda não estão na fila.
void SlideConversionController::enqueue(const QString &file)
{
    if (!SlideFiles::isPresentation(file) || !QFileInfo::exists(file) || SlideCache::isReady(file))
        return;
    if (m_failures.contains(file) || m_running == file || m_queue.contains(file))
        return;
    qCInfo(lcApp) << "Apresentação na fila de conversão:" << file;
    m_queue.append(file);
    startNext();
}

void SlideConversionController::startNext()
{
    if (m_runner->busy() || !m_running.isEmpty() || m_queue.isEmpty())
        return;
    m_running = m_queue.takeFirst();
    m_program.clear();
    m_slidesDone = 0;
    m_slidesTotal = 0;
    m_clock.start();
    m_runner->start(conversionFor(m_running));
}

SlideConversion SlideConversionController::conversionFor(const QString &file) const
{
    SlideConversion conversion;
    conversion.source = file;
    conversion.pdf = SlideCache::pdfFor(file);
    conversion.pagesFolder = SlideCache::pagesFolderFor(file);
    conversion.pageSize = m_pageSize ? m_pageSize() : DefaultPageSize;
    conversion.timeout = m_timeout;
    return conversion;
}

void SlideConversionController::showProgress(int done, int total)
{
    m_slidesDone = done;
    m_slidesTotal = total;
    if (runningWatched())
        emit changed();
}

void SlideConversionController::finish(const SlideConversion::Result &result)
{
    const QString file = std::exchange(m_running, {});
    if (result.outcome == SlideConversion::Outcome::Converted) {
        qCInfo(lcApp) << "Apresentação convertida com o" << m_program << "em" << m_clock.elapsed() << "ms:"
                      << file;
        refreshInputsUsing(file);
        emit converted(file);
    } else if (result.outcome != SlideConversion::Outcome::Canceled) {
        qCWarning(lcApp) << "Conversão da apresentação falhou em" << m_clock.elapsed() << "ms:" << file
                         << result.errors;
        m_failures.insert(file, result);
    }
    emit changed();
    startNext();
}

void SlideConversionController::convertProjectInputs()
{
    for (const Input &input : m_inputs->inputs())
        enqueue(slidesFile(input));
}

void SlideConversionController::refreshInputsUsing(const QString &file)
{
    if (!m_engine)
        return;
    for (const Input &input : m_inputs->inputs()) {
        if (slidesFile(input) == file)
            m_engine->updateInput(input);
    }
}

QString SlideConversionController::messageFor(const QString &file, const SlideConversion::Result &result) const
{
    const QString name = QFileInfo(file).fileName();
    if (result.outcome == SlideConversion::Outcome::NoConverter)
        return tr("Nenhum programa deste computador abre %1. Instale o LibreOffice (gratuito) e tente de novo, "
                  "ou exporte a apresentação em PDF (Arquivo › Exportar › PDF) e escolha o PDF.")
            .arg(name);
    return tr("Não foi possível converter %1 (%2). Tente de novo ou exporte a apresentação em PDF "
              "(Arquivo › Exportar › PDF) e escolha o PDF.")
        .arg(name, result.errors.join(QStringLiteral("; ")));
}

} // namespace fourclip
