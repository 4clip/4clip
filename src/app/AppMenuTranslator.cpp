#include "AppMenuTranslator.h"

#include <cstring>
#include <utility>

namespace fourclip {

namespace {

// O Qt procura primeiro em QMenuBar (onde o qtbase traduz) e depois em MAC_APPLICATION_MENU.
constexpr const char *MenuContexts[] = {"QMenuBar", "MAC_APPLICATION_MENU"};
constexpr const char *PreferencesSource = "Preferences...";

bool isMenuContext(const char *context)
{
    for (const char *menu : MenuContexts) {
        if (std::strcmp(context, menu) == 0)
            return true;
    }
    return false;
}

} // namespace

AppMenuTranslator::AppMenuTranslator(QString preferencesText, QObject *parent)
    : QTranslator(parent)
    , m_preferencesText(std::move(preferencesText))
{
}

QString AppMenuTranslator::translate(const char *context, const char *sourceText, const char *, int) const
{
    if (context && sourceText && isMenuContext(context) && std::strcmp(sourceText, PreferencesSource) == 0)
        return m_preferencesText;
    return {};
}

} // namespace fourclip
