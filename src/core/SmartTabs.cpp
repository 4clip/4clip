#include "SmartTabs.h"

#include <QCoreApplication>

#include <algorithm>

namespace fourclip {
namespace SmartTabs {

namespace {

// Q_DECLARE_TR_FUNCTIONS fixa o contexto: o lupdate grava o mesmo que o Text::tr() procura.
struct Text
{
    Q_DECLARE_TR_FUNCTIONS(SmartTabs)
};

QString prefix()
{
    return QStringLiteral("smart:");
}

QString slug(Category category)
{
    switch (category) {
    case Category::Cameras: return QStringLiteral("cameras");
    case Category::Media: return QStringLiteral("media");
    case Category::Church: return QStringLiteral("church");
    }
    return {};
}

} // namespace

QList<Category> all()
{
    return {Category::Cameras, Category::Media, Category::Church};
}

Category categoryOf(InputKind::Value kind)
{
    switch (kind) {
    case InputKind::Camera:
    case InputKind::Screen:
    case InputKind::Network:
    case InputKind::Stream: return Category::Cameras;
    case InputKind::Video:
    case InputKind::Image:
    case InputKind::List: return Category::Media;
    case InputKind::Slides:
    case InputKind::Title:
    case InputKind::Browser:
    case InputKind::Plugin: return Category::Church;
    }
    return Category::Media;
}

QString keyOf(Category category)
{
    return prefix() + slug(category);
}

bool isSmartKey(const QString &key)
{
    return key.startsWith(prefix());
}

bool matches(const QString &key, InputKind::Value kind)
{
    return isSmartKey(key) && key == keyOf(categoryOf(kind));
}

QString label(Category category)
{
    switch (category) {
    case Category::Cameras: return Text::tr("Câmeras");
    case Category::Media: return Text::tr("Mídia");
    case Category::Church: return Text::tr("Igreja");
    }
    return {};
}

// Do mockup TabsManage (as mesmas da paleta das abas): azul, roxo e verde.
QColor color(Category category)
{
    switch (category) {
    case Category::Cameras: return QColor(0x25, 0x63, 0xEB);
    case Category::Media: return QColor(0x7C, 0x3A, 0xED);
    case Category::Church: return QColor(0x0F, 0x76, 0x6E);
    }
    return {};
}

int countIn(Category category, const QList<Input> &inputs)
{
    return int(std::count_if(inputs.cbegin(), inputs.cend(),
                             [category](const Input &input) { return categoryOf(input.kind) == category; }));
}

QList<Category> visible(const QList<Input> &inputs)
{
    QList<Category> result;
    for (Category category : all()) {
        if (countIn(category, inputs) > 0)
            result.append(category);
    }
    return result;
}

} // namespace SmartTabs
} // namespace fourclip
