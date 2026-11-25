#include "ObsBrowserSource.h"

#include "BrowserUrl.h"
#include "Logging.h"

#include <QStringList>

namespace fourclip::ObsBrowserSource {

namespace {

constexpr const char *Type = "browser_source";
constexpr const char *RefreshButton = "refreshnocache";
constexpr int NoPageControl = 0; // a página não mexe na libobs (webpage_control_level)
constexpr double PercentScale = 100.0;

// O padrão do obs-browser: corpo sem margem nem rolagem. Transparente, sem cor de fundo.
const QString BaseCss = QStringLiteral("body { margin: 0px auto; overflow: hidden; }");
const QString TransparentCss = QStringLiteral("body { background-color: rgba(0, 0, 0, 0); }");
const QString WhiteCss = QStringLiteral("html { background-color: #ffffff; }");

void fill(obs_data_t *settings, const BrowserSource &page)
{
    const QString file = BrowserUrl::localFile(page.url);
    obs_data_set_bool(settings, "is_local_file", !file.isEmpty());
    obs_data_set_string(settings, "local_file", file.toUtf8().constData());
    obs_data_set_string(settings, "url", BrowserUrl::resolved(page.url).toString().toUtf8().constData());
    obs_data_set_int(settings, "width", page.size.width());
    obs_data_set_int(settings, "height", page.size.height());
    obs_data_set_bool(settings, "fps_custom", true);
    obs_data_set_int(settings, "fps", page.fps);
    obs_data_set_string(settings, "css", css(page).toUtf8().constData());
    obs_data_set_bool(settings, "reroute_audio", true);
    obs_data_set_bool(settings, "restart_when_active", page.reloadOnAir);
    obs_data_set_bool(settings, "shutdown", page.stopOffAir);
    obs_data_set_int(settings, "webpage_control_level", NoPageControl);
}

} // namespace

bool available()
{
    return obs_source_get_display_name(Type) != nullptr;
}

OBSSourceAutoRelease create(const BrowserSource &page, const QString &name)
{
    OBSDataAutoRelease settings = obs_data_create();
    fill(settings, page);
    OBSSourceAutoRelease source = obs_source_create_private(Type, name.toUtf8().constData(), settings);
    if (!source) {
        qCWarning(lcEngine) << "Fonte de navegador não criada:" << name;
        return source;
    }
    // Nasce calada sem "Áudio da página"; daí em diante o mudo é do ObsInputScenes::applyMute.
    obs_source_set_muted(source, !page.pageAudio);
    qCInfo(lcEngine).noquote() << "Navegador" << name << BrowserUrl::label(page.url) << page.size;
    return source;
}

void update(obs_source_t *source, const BrowserSource &page)
{
    OBSDataAutoRelease settings = obs_data_create();
    fill(settings, page);
    obs_source_update(source, settings);
}

bool isBrowser(obs_source_t *source)
{
    const char *id = source ? obs_source_get_id(source) : nullptr;
    return id && qstrcmp(id, Type) == 0;
}

void reload(obs_source_t *source)
{
    if (!isBrowser(source))
        return;
    obs_properties_t *properties = obs_source_properties(source);
    if (obs_property_t *button = obs_properties_get(properties, RefreshButton))
        obs_property_button_clicked(button, source);
    obs_properties_destroy(properties);
}

QString css(const BrowserSource &page)
{
    QStringList parts{BaseCss, page.transparent ? TransparentCss : WhiteCss};
    if (page.zoomPercent != BrowserSource::DefaultZoomPercent)
        parts.append(QStringLiteral("html { zoom: %1; }").arg(page.zoomPercent / PercentScale));
    if (!page.css.trimmed().isEmpty())
        parts.append(page.css);
    return parts.join(QLatin1Char('\n'));
}

} // namespace fourclip::ObsBrowserSource
