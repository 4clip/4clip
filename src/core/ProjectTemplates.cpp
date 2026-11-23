#include "ProjectTemplates.h"

#include "BasicTemplates.h"
#include "ChurchTemplate.h"
#include "ConferenceTemplate.h"
#include "DemoProject.h"
#include "PodcastTemplate.h"
#include "SportsTemplate.h"
#include "TemplateText.h"
#include "WeddingTemplate.h"

#include <array>

namespace take {
namespace ProjectTemplates {

namespace {

ProjectTemplate sampleInfo()
{
    return {QStringLiteral("sample"), TemplateText::tr("Exemplo: evento de domingo"),
            TemplateText::tr("O projeto de demonstração, com abas, títulos, lista e slides para explorar."),
            {TemplateText::tr("3 câmeras"), TemplateText::tr("Abas"), TemplateText::tr("Exemplo")},
            ProjectTemplate::Section::Example};
}

// Um modelo: o cartão da tela, a montagem do projeto e as vagas de plugin (nullptr: nenhuma).
// Modelo novo = um arquivo em src/core/templates e uma linha aqui; a ordem da lista é a ordem
// da tela.
struct Entry
{
    ProjectTemplate (*info)();
    Project (*create)();
    QList<TemplatePluginSlot> (*pluginSlots)();
};

const auto &registry()
{
    static const auto entries = std::to_array<Entry>({
        {&BasicTemplates::emptyInfo, &BasicTemplates::empty, nullptr},
        {&ChurchTemplate::info, &ChurchTemplate::create, nullptr},
        {&SportsTemplate::info, &SportsTemplate::create, &SportsTemplate::pluginSlots},
        {&ConferenceTemplate::info, &ConferenceTemplate::create, nullptr},
        {&WeddingTemplate::info, &WeddingTemplate::create, nullptr},
        {&PodcastTemplate::info, &PodcastTemplate::create, nullptr},
        {&BasicTemplates::twoCamerasInfo, &BasicTemplates::twoCameras, nullptr},
        {&BasicTemplates::simpleStreamInfo, &BasicTemplates::simpleStream, nullptr},
        {&sampleInfo, &makeDemoProject, nullptr},
    });
    return entries;
}

} // namespace

QList<ProjectTemplate> all()
{
    QList<ProjectTemplate> list;
    for (const Entry &entry : registry())
        list.append(entry.info());
    return list;
}

QString sectionKey(ProjectTemplate::Section section)
{
    switch (section) {
    case ProjectTemplate::Section::Event: return QStringLiteral("event");
    case ProjectTemplate::Section::Example: return QStringLiteral("example");
    case ProjectTemplate::Section::Start: return QStringLiteral("start");
    case ProjectTemplate::Section::Basic: break;
    }
    return QStringLiteral("basic");
}

Project create(const QString &key)
{
    for (const Entry &entry : registry()) {
        if (entry.info().key == key)
            return entry.create();
    }
    return BasicTemplates::empty();
}

QList<TemplatePluginSlot> pluginSlots(const QString &key)
{
    for (const Entry &entry : registry()) {
        if (entry.info().key == key)
            return entry.pluginSlots ? entry.pluginSlots() : QList<TemplatePluginSlot>();
    }
    return {};
}

} // namespace ProjectTemplates
} // namespace take
