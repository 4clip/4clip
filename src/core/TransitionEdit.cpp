#include "TransitionEdit.h"

#include <QUrl>

#include <array>
#include <functional>
#include <utility>

namespace fourclip::TransitionEdit {

namespace {

// Cada campo troca um valor da spec; devolve false se o valor não é aceito.
using FieldEdit = std::function<bool(TransitionSpec &, const QVariant &)>;

bool setKind(TransitionSpec &spec, const QVariant &value)
{
    const auto kind = Transitions::kindFromName(value.toString());
    if (!kind)
        return false;
    if (spec.kind == TransitionKind::Cut)
        spec.durationMs = TransitionSpec::DefaultDurationMs;
    spec.kind = *kind;
    return true;
}

bool setDuration(TransitionSpec &spec, const QVariant &value)
{
    bool ok = false;
    const int durationMs = value.toInt(&ok);
    if (ok)
        spec.durationMs = durationMs;
    return ok;
}

bool setDirection(TransitionSpec &spec, const QVariant &value)
{
    const auto direction = Transitions::directionFromName(value.toString());
    if (direction)
        spec.wipeDirection = *direction;
    return direction.has_value();
}

bool setCutPoint(TransitionSpec &spec, const QVariant &value)
{
    bool ok = false;
    const int cutPoint = value.toInt(&ok);
    if (ok)
        spec.stinger.cutPoint = cutPoint;
    return ok;
}

// Trocar a unidade volta ao padrão dela: manter o número faria 50 % virar 50 ms (corte logo no
// começo do vídeo) e 800 ms virar 100 % (corte depois do fim).
bool setCutPointUnit(TransitionSpec &spec, const QVariant &value)
{
    const auto unit = Transitions::cutPointUnitFromName(value.toString());
    if (!unit)
        return false;
    if (*unit != spec.stinger.cutPointUnit) {
        spec.stinger.cutPointUnit = *unit;
        spec.stinger.cutPoint = StingerSettings::defaultCutPoint(*unit);
    }
    return true;
}

const std::array<std::pair<QLatin1String, FieldEdit>, 7> Fields{{
    {QLatin1String("kind"), setKind},
    {QLatin1String("durationMs"), setDuration},
    {QLatin1String("wipeDirection"), setDirection},
    {QLatin1String("video"),
     [](TransitionSpec &spec, const QVariant &value) {
         spec.stinger.videoPath = localPath(value.toString());
         return true;
     }},
    {QLatin1String("audio"),
     [](TransitionSpec &spec, const QVariant &value) {
         spec.stinger.audioPath = localPath(value.toString());
         return true;
     }},
    {QLatin1String("cutPoint"), setCutPoint},
    {QLatin1String("cutPointUnit"), setCutPointUnit},
}};

} // namespace

TransitionSpec apply(const TransitionSpec &spec, const QString &field, const QVariant &value)
{
    for (const auto &[name, edit] : Fields) {
        if (name != field)
            continue;
        TransitionSpec edited = spec;
        return edit(edited, value) ? edited.normalized() : spec;
    }
    return spec;
}

QString localPath(const QString &pathOrUrl)
{
    const QUrl url(pathOrUrl);
    return url.isLocalFile() ? url.toLocalFile() : pathOrUrl.trimmed();
}

} // namespace fourclip::TransitionEdit
