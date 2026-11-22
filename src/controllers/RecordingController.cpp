#include "RecordingController.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QUrl>

#include <utility>

namespace take {

namespace {

constexpr double BytesPerGigabyte = 1'000'000'000.0;
constexpr int SecondsPerMinute = 60;
constexpr int MegabytesPerGigabyte = 1000;
// Faixas do "cabe aproximadamente" (design/mockup/Recording): menos que um evento longo,
// alguns eventos, sobra.
constexpr double LowDiskHours = 4.0;
constexpr double SomeDiskHours = 12.0;
constexpr int MaxCounter = 9999;

bool taken(const QString &path, const QSet<QString> &reserved)
{
    return reserved.contains(path) || QFileInfo::exists(path);
}

RecordingTarget::Codec engineCodec(RecordingSettings::Codec codec)
{
    switch (codec) {
    case RecordingSettings::Codec::H264: return RecordingTarget::Codec::H264;
    case RecordingSettings::Codec::Hevc: return RecordingTarget::Codec::Hevc;
    case RecordingSettings::Codec::ProRes: return RecordingTarget::Codec::ProRes;
    }
    return RecordingTarget::Codec::H264;
}

// Pasta que já existe (ela ou o primeiro ancestral), para medir o disco.
QString existingAncestor(QString path)
{
    while (!QFileInfo::exists(path)) {
        const QString parent = QFileInfo(path).absolutePath();
        if (parent == path)
            return QDir::rootPath();
        path = parent;
    }
    return path;
}

} // namespace

RecordingController::RecordingController(std::function<QString()> presetName, Clock clock, QObject *parent)
    : RecordingController(std::move(presetName), std::move(clock), EffectiveMix(), parent)
{
}

RecordingController::RecordingController(std::function<QString()> presetName, Clock clock,
                                         EffectiveMix effectiveMix, QObject *parent)
    : QObject(parent)
    , m_presetName(std::move(presetName))
    , m_clock(clock ? std::move(clock) : Clock([] { return QDateTime::currentDateTime(); }))
    , m_effectiveMix(std::move(effectiveMix))
{
    Q_ASSERT(m_presetName);
}

void RecordingController::reset(const RecordingSettings &settings)
{
    m_settings = settings;
    emit changed();
}

QString RecordingController::folder() const
{
    return m_settings.folder.isEmpty() ? defaultFolder() : m_settings.folder;
}

QString RecordingController::example() const
{
    return m_settings.fileName(m_presetName(), m_clock());
}

bool RecordingController::folderAvailable() const
{
    const QString dir = folder();
    return QFileInfo::exists(dir) ? QFileInfo(dir).isWritable() : QFileInfo(existingAncestor(dir)).isWritable();
}

QVariantMap RecordingController::disk() const
{
    if (!folderAvailable())
        return {{QStringLiteral("available"), false}};
    const QStorageInfo storage(existingAncestor(folder()));
    const double free = storage.bytesAvailable() / BytesPerGigabyte;
    return {
        {QStringLiteral("available"), true},
        {QStringLiteral("volume"), storage.displayName()},
        {QStringLiteral("freeGigabytes"), free},
        {QStringLiteral("totalGigabytes"), storage.bytesTotal() / BytesPerGigabyte},
        {QStringLiteral("hours"), free / totalGigabytesPerHour()},
        {QStringLiteral("level"), diskLevel(free / totalGigabytesPerHour())},
    };
}

QString RecordingController::diskLevel(double hours)
{
    if (hours < LowDiskHours)
        return QStringLiteral("low");
    return hours < SomeDiskHours ? QStringLiteral("some") : QStringLiteral("plenty");
}

QVariantList RecordingController::recent() const
{
    QVariantList list;
    const QFileInfoList files = QDir(folder()).entryInfoList({QStringLiteral("*.mp4"), QStringLiteral("*.mov"), QStringLiteral("*.wav")},
                                                             QDir::Files, QDir::Time);
    for (const QFileInfo &file : files.mid(0, RecentCount))
        list.append(QVariantMap{{QStringLiteral("name"), file.fileName()}, {QStringLiteral("path"), file.filePath()}});
    return list;
}

void RecordingController::update(const QVariantMap &fields)
{
    QVariantMap merged = m_settings.toMap();
    for (auto it = fields.cbegin(); it != fields.cend(); ++it)
        merged.insert(it.key(), it.value());
    const RecordingSettings updated = RecordingSettings::fromMap(merged);
    if (updated == m_settings)
        return;
    m_settings = updated;
    emit changed();
}

void RecordingController::setMultiCorder(const MultiCorderSettings &multiCorder)
{
    if (multiCorder == m_settings.multiCorder)
        return;
    m_settings.multiCorder = multiCorder;
    emit changed();
}

void RecordingController::setAudioOnlyInputs(const QSet<InputId> &inputs)
{
    if (inputs == m_audioOnly)
        return;
    m_audioOnly = inputs;
    emit changed();
}

bool RecordingController::openFolder()
{
    const QString dir = folder();
    if (!QDir().mkpath(dir) || !QDesktopServices::openUrl(QUrl::fromLocalFile(dir))) {
        emit failed(tr("Não foi possível abrir a pasta %1.").arg(dir));
        return false;
    }
    return true;
}

QString RecordingController::defaultFolder()
{
    return QStandardPaths::writableLocation(QStandardPaths::MoviesLocation) + QStringLiteral("/Take");
}

RecordingTarget RecordingController::target(QString *error) const
{
    RecordingTarget target;
    auto naming = RecordingSettings::FileNaming::program(m_presetName());
    target.path = choosePath(naming, error, {});
    if (target.path.isEmpty())
        return {};
    target.folder = folder();
    // Mesmo {contador} do primeiro arquivo: as partes da gravação dividida são dela.
    target.namePattern = m_settings.patternFor(naming);
    target.extension = m_settings.extension();
    target.codec = engineCodec(m_settings.codec());
    target.videoKbps = m_settings.videoKbps();
    target.audioKbps = RecordingSettings::AudioKbps;
    target.audioMix = audioMixEffective();
    if (m_settings.split == RecordingSettings::Split::ByTime)
        target.splitSeconds = m_settings.splitMinutes * SecondsPerMinute;
    if (m_settings.split == RecordingSettings::Split::BySize)
        target.splitMegabytes = m_settings.splitGigabytes * MegabytesPerGigabyte;
    return target;
}

QString RecordingController::filePath(const RecordingSettings::FileNaming &naming, QString *error,
                                      const QSet<QString> &reserved) const
{
    RecordingSettings::FileNaming chosen = naming;
    return choosePath(chosen, error, reserved);
}

QString RecordingController::choosePath(RecordingSettings::FileNaming &naming, QString *error,
                                        const QSet<QString> &reserved) const
{
    const QString dir = folder();
    if (!QDir().mkpath(dir) || !QFileInfo(dir).isWritable()) {
        *error = tr("Não foi possível gravar na pasta %1. Escolha outra em Configurações › Gravação.").arg(dir);
        return {};
    }
    const QDateTime when = m_clock();
    if (m_settings.usesCounter(naming.kind))
        return countedPath(dir, naming, when, reserved);
    return freePath(dir, m_settings.fileName(naming, when), reserved);
}

OutputEncoding RecordingController::isoEncoding() const
{
    return {engineCodec(m_settings.isoCodec()), m_settings.isoVideoKbps(), RecordingSettings::AudioKbps,
            audioMixEffective()};
}

OutputEncoding RecordingController::programEncoding() const
{
    return {engineCodec(m_settings.codec()), m_settings.videoKbps(), RecordingSettings::AudioKbps,
            audioMixEffective()};
}

// {contador}: o primeiro número cujo arquivo ainda não existe ("_001", "_002"...).
QString RecordingController::countedPath(const QString &folder, RecordingSettings::FileNaming &naming,
                                         const QDateTime &when, const QSet<QString> &reserved) const
{
    for (naming.counter = 1; naming.counter <= MaxCounter; ++naming.counter) {
        const QString path = QStringLiteral("%1/%2").arg(folder, m_settings.fileName(naming, when));
        if (!taken(path, reserved))
            return path;
    }
    naming.counter = MaxCounter;
    return freePath(folder, m_settings.fileName(naming, when), reserved);
}

// "Evento.mp4" já existe (duas gravações no mesmo segundo, ou dois inputs com o mesmo nome):
// "Evento (2).mp4".
QString RecordingController::freePath(const QString &folder, const QString &fileName, const QSet<QString> &reserved)
{
    const QFileInfo info(fileName);
    QString path = QStringLiteral("%1/%2").arg(folder, fileName);
    for (int copy = 2; taken(path, reserved); ++copy)
        path = QStringLiteral("%1/%2 (%3).%4").arg(folder, info.completeBaseName()).arg(copy).arg(info.suffix());
    return path;
}

} // namespace take
