#include "SlideLayout.h"

namespace fourclip {
namespace SlideLayouts {

namespace {

const QString FullScreenName = QStringLiteral("fullScreen");
const QString LowerThirdName = QStringLiteral("lowerThird");

} // namespace

QString name(SlideLayout layout)
{
    return layout == SlideLayout::LowerThird ? LowerThirdName : FullScreenName;
}

SlideLayout fromName(const QString &name)
{
    return name == LowerThirdName ? SlideLayout::LowerThird : SlideLayout::FullScreen;
}

SlideLayout guessFromDetail(const QString &detail)
{
    const bool lowerThird = detail.endsWith(QLatin1String("lower third"), Qt::CaseInsensitive);
    return lowerThird ? SlideLayout::LowerThird : SlideLayout::FullScreen;
}

} // namespace SlideLayouts
} // namespace fourclip
