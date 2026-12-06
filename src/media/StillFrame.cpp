#include "StillFrame.h"

#include "ImageDecode.h"
#include "Logging.h"

#include <QThreadPool>

#include <utility>

namespace fourclip {

namespace {

// Duas leituras ao mesmo tempo no máximo: no notebook fraco da igreja, mais que isso disputa a
// CPU com a thread de vídeo. A página que o operador pediu passa na frente das antecipadas.
constexpr int ReadThreads = 2;
constexpr int UrgentPriority = 1;
constexpr int PrefetchPriority = 0;

QThreadPool &readPool()
{
    static QThreadPool pool;
    static const bool configured = [] {
        pool.setMaxThreadCount(ReadThreads);
        return true;
    }();
    Q_UNUSED(configured)
    return pool;
}

} // namespace

std::shared_ptr<StillFrame> StillFrame::create(QSize bounds)
{
    return std::shared_ptr<StillFrame>(new StillFrame(bounds));
}

StillFrame::StillFrame(QSize bounds)
    : m_bounds(bounds)
{
}

void StillFrame::show(const QImage &image)
{
    const QImage prepared = ImageDecode::prepared(image, m_bounds);
    const QMutexLocker lock(&m_lock);
    m_wanted.clear();
    m_pending = prepared;
    trimCache();
}

bool StillFrame::load(const QString &file, const QStringList &upcoming)
{
    const QMutexLocker lock(&m_lock);
    const bool cached = want(file, upcoming);
    if (!cached && !m_reading.contains(file))
        startRead(file, Urgency::Now);
    readAhead();
    return cached;
}

void StillFrame::loadNow(const QString &file, const QStringList &upcoming)
{
    {
        const QMutexLocker lock(&m_lock);
        const bool cached = want(file, upcoming);
        readAhead();
        if (cached)
            return;
    }
    finishRead(file, ImageDecode::read(file, m_bounds));
}

std::optional<QImage> StillFrame::takePending()
{
    const QMutexLocker lock(&m_lock);
    return std::exchange(m_pending, std::nullopt);
}

bool StillFrame::isCached(const QString &file) const
{
    const QMutexLocker lock(&m_lock);
    return m_cache.contains(file);
}

void StillFrame::waitForReads()
{
    readPool().waitForDone();
}

// Com m_lock preso. O cache fica só com o pedido e os próximos (quem só usa load, como os quadros
// em arquivo de um plugin, não acumula imagens). true se a imagem já estava lida.
bool StillFrame::want(const QString &file, const QStringList &upcoming)
{
    m_wanted = file;
    m_upcoming = upcoming;
    trimCache();
    const auto cached = m_cache.constFind(file);
    if (cached == m_cache.cend())
        return false;
    m_pending = *cached;
    return true;
}

// Com m_lock preso.
void StillFrame::readAhead()
{
    for (const QString &file : std::as_const(m_upcoming)) {
        if (!m_cache.contains(file) && !m_reading.contains(file))
            startRead(file, Urgency::Later);
    }
}

// Com m_lock preso.
void StillFrame::startRead(const QString &file, Urgency urgency)
{
    m_reading.insert(file);
    const std::weak_ptr<StillFrame> weak = weak_from_this();
    const QSize bounds = m_bounds;
    readPool().start(
        [weak, file, bounds] {
            const QImage image = ImageDecode::read(file, bounds);
            if (const std::shared_ptr<StillFrame> self = weak.lock())
                self->finishRead(file, image);
        },
        urgency == Urgency::Now ? UrgentPriority : PrefetchPriority);
}

void StillFrame::finishRead(const QString &file, const QImage &image)
{
    if (image.isNull())
        qCWarning(lcEngine).noquote() << "Imagem não abriu:" << file;
    const QMutexLocker lock(&m_lock);
    m_reading.remove(file);
    if (file == m_wanted)
        m_pending = image;
    if (file == m_wanted || m_upcoming.contains(file))
        m_cache.insert(file, image);
}

// Com m_lock preso.
void StillFrame::trimCache()
{
    for (auto it = m_cache.begin(); it != m_cache.end();) {
        if (it.key() == m_wanted || m_upcoming.contains(it.key()))
            ++it;
        else
            it = m_cache.erase(it);
    }
}

} // namespace fourclip
