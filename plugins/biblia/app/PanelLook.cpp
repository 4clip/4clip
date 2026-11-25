#include "PanelLook.h"

namespace fourclip::biblia::PanelLook {

namespace {

using plugincommon::Appearance;
using plugincommon::PresentationSetting;

Appearance overCamera()
{
    Appearance appearance;
    appearance.boxEnabled = false;
    appearance.boxPosition = Appearance::Position::Center;
    appearance.textShadow = true;
    return appearance;
}

} // namespace

PresentationSetting settingFor(const DisplayStyle &style)
{
    PresentationSetting setting;
    setting.lyricColor = Qt::white;
    setting.chorusColor = Qt::white;
    setting.fontSize = FontSize;
    switch (style.model) {
    case DisplayStyle::Model::Fullscreen:
        setting.style = PresentationSetting::Style::Fullscreen;
        break;
    case DisplayStyle::Model::LowerThird:
        setting.style = PresentationSetting::Style::LowerThird;
        break;
    case DisplayStyle::Model::OverCamera:
        setting.style = PresentationSetting::Style::LowerThird;
        setting.hasAppearance = true;
        setting.appearance = overCamera();
        break;
    }
    return setting;
}

} // namespace fourclip::biblia::PanelLook
