#include "InputBinding.h"

namespace fourclip::meuhinario {

namespace {

const QString SettingKey = QStringLiteral("setting");
const QString PresentationKey = QStringLiteral("presentation");
const QString ShowKey = QStringLiteral("show");
const QString FirstHymnKey = QStringLiteral("firstHymn");
const QString FirstVerseKey = QStringLiteral("firstVerse");
const QString TransparentKey = QStringLiteral("transparentBackground");

} // namespace

InputBinding InputBinding::fromState(const QVariantMap &state)
{
    InputBinding binding;
    binding.settingId = state.value(SettingKey).toInt();
    const QString presentation = state.value(PresentationKey).toString();
    if (!presentation.isEmpty())
        binding.presentation = presentation;
    binding.show = state.value(ShowKey).toMap();
    binding.firstHymn = state.value(FirstHymnKey).toInt();
    binding.firstVerse = state.value(FirstVerseKey).toInt();
    binding.transparentBackground = state.value(TransparentKey).toBool();
    return binding;
}

QVariantMap InputBinding::toState(const Presentation &current) const
{
    QVariantMap state{{SettingKey, settingId}, {PresentationKey, presentation}, {ShowKey, current.toMap()}};
    if (transparentBackground)
        state.insert(TransparentKey, true);
    return state;
}

} // namespace fourclip::meuhinario
