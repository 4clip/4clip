#include "CameraResolution.h"

#include "Input.h"

namespace fourclip::CameraResolution {

namespace {

const QChar Separator = QLatin1Char('x');

} // namespace

QString key()
{
    return QStringLiteral("resolution");
}

QString automatic()
{
    return QStringLiteral("auto");
}

QStringList known()
{
    // Os presets do plugin de câmera do macOS (AVCaptureSessionPreset<L>x<A>).
    return {QStringLiteral("3840x2160"), QStringLiteral("1920x1080"), QStringLiteral("1280x720"),
        QStringLiteral("640x480")};
}

QString of(const Input &input)
{
    const QString id = input.settings.value(key()).toString();
    return known().contains(id) ? id : automatic();
}

QSize size(const QString &id)
{
    if (!known().contains(id))
        return {};
    const qsizetype separator = id.indexOf(Separator);
    return {id.left(separator).toInt(), id.mid(separator + 1).toInt()};
}

QString effective(const QString &id, const QStringList &supported)
{
    return known().contains(id) && supported.contains(id) ? id : automatic();
}

QString closestTo(QSize target, const QStringList &supported)
{
    const qint64 wanted = qint64(target.width()) * target.height();
    QString above;
    // known() vai da maior para a menor: a primeira que cabe é a maior abaixo (ou a igual).
    for (const QString &id : known()) {
        if (!supported.contains(id))
            continue;
        const QSize candidate = size(id);
        if (qint64(candidate.width()) * candidate.height() <= wanted)
            return id;
        above = id;
    }
    return above.isEmpty() ? automatic() : above;
}

} // namespace fourclip::CameraResolution
