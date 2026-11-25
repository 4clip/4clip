#include "ApiSnapshots.h"

#include "ApiInputs.h"
#include "Engine.h"
#include "InputModel.h"
#include "Logging.h"
#include "ThumbnailHost.h"

#include <QBuffer>
#include <QElapsedTimer>

#include <algorithm>

namespace fourclip {

namespace {

constexpr int AspectWidth = 16;
constexpr int AspectHeight = 9;

qint64 monotonicMs()
{
    static QElapsedTimer clock;
    if (!clock.isValid())
        clock.start();
    return clock.elapsed();
}

} // namespace

ApiSnapshots::ApiSnapshots(Parts parts, QObject *parent)
    : QObject(parent)
    , m_parts(std::move(parts))
    , m_thumbnails(m_parts.thumbnails)
{
    Q_ASSERT(m_parts.thumbnails && m_parts.inputs);
    connect(m_parts.thumbnails, &ThumbnailHost::frameReady, this, &ApiSnapshots::receive);
    m_pruneTimer.setInterval(PruneIntervalMs);
    connect(&m_pruneTimer, &QTimer::timeout, this, &ApiSnapshots::prune);
}

ApiSnapshots::Request ApiSnapshots::parse(const QString &target, const QString &input, const QString &width) const
{
    int pixels = DefaultWidth;
    if (!width.trimmed().isEmpty()) {
        bool ok = false;
        pixels = width.trimmed().toInt(&ok);
        if (!ok || pixels <= 0)
            return {0, 0, Request::Problem::BadRequest, tr("Largura inválida: %1").arg(width)};
    }
    pixels = widthStep(pixels);
    const QString chosen = target.trimmed().toLower();
    if (chosen == QLatin1String("program"))
        return {ProgramThumbnailKey, pixels, Request::Problem::None, {}};
    if (chosen == QLatin1String("preview"))
        return {PreviewThumbnailKey, pixels, Request::Problem::None, {}};
    if (!chosen.isEmpty())
        return {0, 0, Request::Problem::BadRequest, tr("Alvo desconhecido: %1 (use program ou preview).").arg(target)};
    return inputRequest(input, pixels);
}

int ApiSnapshots::widthStep(int width)
{
    const auto step = std::find_if(Widths.cbegin(), Widths.cend(), [width](int each) { return each >= width; });
    return step == Widths.cend() ? Widths.back() : *step;
}

ApiSnapshots::Request ApiSnapshots::inputRequest(const QString &input, int width) const
{
    if (input.trimmed().isEmpty())
        return {0, 0, Request::Problem::BadRequest, tr("Informe target=program, target=preview ou input=id:N.")};
    const InputId id = ApiInputs::resolve(*m_parts.inputs, input);
    if (id == NoInput)
        return {0, 0, Request::Problem::NotFound, tr("Input não encontrado: %1").arg(input)};
    return {id, width, Request::Problem::None, {}};
}

ApiSnapshots::Snapshot ApiSnapshots::take(int key, int width)
{
    if (!m_thumbnails || !m_thumbnails->available())
        return {Snapshot::Status::Unavailable, {}};
    renewInterest(key);
    const auto frame = m_frames.find(key);
    if (frame == m_frames.end() || frame->image.isNull())
        return {Snapshot::Status::Pending, {}};
    const QByteArray jpeg = jpegOf(*frame, widthStep(width));
    if (jpeg.isEmpty()) // sem o plugin de JPEG do Qt
        return {Snapshot::Status::Unavailable, {}};
    return {Snapshot::Status::Ready, jpeg};
}

// Renova o interesse e pede ao motor o que falta (alvo novo, ou input com quadro velho).
void ApiSnapshots::renewInterest(int key)
{
    m_interest.insert(key, now());
    if (!m_pruneTimer.isActive())
        m_pruneTimer.start();
    publishKeys();
}

void ApiSnapshots::prune()
{
    const qint64 oldest = now() - InterestMs;
    m_interest.removeIf([oldest](const auto &entry) { return entry.value() < oldest; });
    m_frames.removeIf([this](const auto &entry) { return !m_interest.contains(entry.key()); });
    if (m_interest.isEmpty())
        m_pruneTimer.stop();
    publishKeys();
}

// Só os alvos pedidos; os quadros das views da tela também chegam e são ignorados.
void ApiSnapshots::receive(int key, const QImage &image)
{
    if (!m_interest.contains(key) || image.isNull())
        return;
    Frame &frame = m_frames[key];
    frame.image = image;
    frame.receivedAtMs = now();
    frame.jpegByWidth.clear();
    if (!needsFrame(key) && m_published.contains(key))
        publishKeys(); // o input já tem quadro fresco: sai do motor
}

bool ApiSnapshots::needsFrame(int key) const
{
    if (key == ProgramThumbnailKey || key == PreviewThumbnailKey)
        return true;
    const auto frame = m_frames.constFind(key);
    return frame == m_frames.cend() || now() - frame->receivedAtMs >= InputRefreshMs;
}

QList<int> ApiSnapshots::wantedKeys() const
{
    QList<int> keys;
    for (auto it = m_interest.cbegin(); it != m_interest.cend(); ++it) {
        if (needsFrame(it.key()))
            keys.append(it.key());
    }
    std::sort(keys.begin(), keys.end());
    return keys;
}

void ApiSnapshots::publishKeys()
{
    const QList<int> keys = wantedKeys();
    if (keys == m_published)
        return;
    m_published = keys;
    if (m_thumbnails)
        m_thumbnails->setRequestedKeys(this, keys);
    qCDebug(lcApi) << "Snapshots pedidos ao motor:" << keys;
}

// A miniatura (16:9) na largura pedida; a altura sai proporcional.
QByteArray ApiSnapshots::jpegOf(Frame &frame, int width)
{
    const auto cached = frame.jpegByWidth.constFind(width);
    if (cached != frame.jpegByWidth.cend())
        return *cached;
    const QSize size(width, std::max(1, width * AspectHeight / AspectWidth));
    const QImage scaled = frame.image.scaled(size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QByteArray jpeg;
    QBuffer buffer(&jpeg);
    buffer.open(QIODevice::WriteOnly);
    scaled.convertToFormat(QImage::Format_RGB888).save(&buffer, "JPEG", JpegQuality);
    frame.jpegByWidth.insert(width, jpeg);
    ++m_encoded;
    return jpeg;
}

qint64 ApiSnapshots::now() const
{
    return m_parts.clock ? m_parts.clock() : monotonicMs();
}

} // namespace fourclip
