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

// Um modelo: o cartão da tela e a montagem do projeto. Modelo novo = um arquivo em
// src/core/templates e uma linha aqui; a ordem da lista é a ordem da tela.
struct Entry
{
    ProjectTemplate (*info)();
    Project (*create)();
};

const auto &registry()
{
    static const auto entries = std::to_array<Entry>({
        {&BasicTemplates::emptyInfo, &BasicTemplates::empty},
        {&ChurchTemplate::info, &ChurchTemplate::create},
        {&SportsTemplate::info, &SportsTemplate::create},
        {&ConferenceTemplate::info, &ConferenceTemplate::create},
        {&WeddingTemplate::info, &WeddingTemplate::create},
        {&PodcastTemplate::info, &PodcastTemplate::create},
        {&BasicTemplates::twoCamerasInfo, &BasicTemplates::twoCameras},
        {&BasicTemplates::simpleStreamInfo, &BasicTemplates::simpleStream},
        {&sampleInfo, &makeDemoProject},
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

} // namespace ProjectTemplates
} // namespace take
