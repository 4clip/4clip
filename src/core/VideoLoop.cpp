#include "VideoLoop.h"

#include "Input.h"

namespace fourclip::VideoLoop {

namespace {
QString openedKey()
{
    return QStringLiteral("loopWhenOpened");
}
} // namespace

QString key()
{
    return QStringLiteral("loop");
}

bool of(const Input &input)
{
    return input.settings.value(key()).toBool();
}

bool appliesTo(const Input &input)
{
    return input.kind == InputKind::Video;
}

bool changed(const Input &before, const Input &after)
{
    return appliesTo(after) && of(before) != of(after);
}

QVariantMap sourceSettings(const Input &input)
{
    QVariantMap settings = input.settings;
    if (appliesTo(input))
        settings.remove(key());
    return settings;
}

void markOpened(QVariantMap &draft, const Input &input)
{
    if (appliesTo(input))
        draft.insert(openedKey(), of(input));
}

void keepCurrent(Input &input, const Input &current, const QVariantMap &draft)
{
    if (!appliesTo(input) || !draft.contains(openedKey()) || of(input) != draft.value(openedKey()).toBool())
        return;
    if (current.settings.contains(key()))
        input.settings.insert(key(), of(current));
    else
        input.settings.remove(key());
}

} // namespace fourclip::VideoLoop
