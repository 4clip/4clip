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
    : QObject(parent)
    , m_presetName(std::move(presetName))
    , m_clock(clock ? std::move(clock) : Clock([] { return QDateTime::currentDateTime(); }))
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
        {QStringLiteral("hours"), free / m_settings.gigabytesPerHour()},
    };
}

QVariantList RecordingController::recent() const
{
    QVariantList list;
    const QFileInfoList files = QDir(folder()).entryInfoList({QStringLiteral("*.mp4"), QStringLiteral("*.mov")},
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
    const QString dir = folder();
    if (!QDir().mkpath(dir) || !QFileInfo(dir).isWritable()) {
        *error = tr("Não foi possível gravar na pasta %1. Escolha outra em Ajustes › Gravação.").arg(dir);
        return {};
    }
    RecordingTarget target;
    target.folder = dir;
    target.path = freePath(dir, m_settings.fileName(m_presetName(), m_clock()));
    target.namePattern = m_settings.patternFor(m_presetName());
    target.extension = m_settings.extension();
    target.codec = engineCodec(m_settings.codec());
    target.videoKbps = m_settings.videoKbps();
    target.audioKbps = RecordingSettings::AudioKbps;
    if (m_settings.split == RecordingSettings::Split::ByTime)
        target.splitSeconds = m_settings.splitMinutes * SecondsPerMinute;
    if (m_settings.split == RecordingSettings::Split::BySize)
        target.splitMegabytes = m_settings.splitGigabytes * MegabytesPerGigabyte;
    return target;
}

// "Culto.mp4" já existe (duas gravações no mesmo segundo): "Culto (2).mp4".
QString RecordingController::freePath(const QString &folder, const QString &fileName) const
{
    const QFileInfo info(fileName);
    QString path = QStringLiteral("%1/%2").arg(folder, fileName);
    for (int copy = 2; QFileInfo::exists(path); ++copy)
        path = QStringLiteral("%1/%2 (%3).%4").arg(folder, info.completeBaseName()).arg(copy).arg(info.suffix());
    return path;
}

} // namespace take
