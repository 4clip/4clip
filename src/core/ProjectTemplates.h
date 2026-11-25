#pragma once

#include "Project.h"
#include "TemplatePluginSlot.h"

#include <QList>
#include <QString>
#include <QStringList>

namespace fourclip {

// Ponto de partida de um preset novo (tela inicial de presets). Nome, descrição e o
// conteúdo criado saem no idioma atual da interface.
struct ProjectTemplate
{
    // Onde o modelo aparece na tela: em "Começar" (o preset vazio), por tipo de evento, nos
    // básicos ou o projeto de exemplo (estes dois em "Outros modelos").
    enum class Section { Start, Basic, Event, Example };

    QString key;
    QString name;
    QString description;
    QStringList tags;
    Section section = Section::Basic;
};

namespace ProjectTemplates {

// "empty"; por tipo de evento "church", "conference", "wedding", "podcast"; depois
// "twoCameras", "simpleStream" e "sample" (o projeto de exemplo), nesta ordem.
QList<ProjectTemplate> all();

// "start", "basic", "event", "example": a chave da seção que vai ao QML.
QString sectionKey(ProjectTemplate::Section section);

// Projeto novo do modelo; chave desconhecida dá o preset vazio.
Project create(const QString &key);

// Inputs do modelo que um plugin pode ocupar (TemplatePluginSlots::apply). Vazio para os modelos
// sem vaga (hoje só o Culto tem) e para chave desconhecida. Quem abre o modelo decide se o plugin está ativo.
QList<TemplatePluginSlot> pluginSlots(const QString &key);

} // namespace ProjectTemplates
} // namespace fourclip
