#pragma once

#include "Project.h"

#include <QList>
#include <QString>
#include <QStringList>

namespace take {

// Ponto de partida de um preset novo (tela inicial de presets). Nome, descrição e o
// conteúdo criado saem no idioma atual da interface.
struct ProjectTemplate
{
    QString key;
    QString name;
    QString description;
    QStringList tags;
};

namespace ProjectTemplates {

// "empty", "twoCameras", "simpleStream", "sample" (o projeto de exemplo), nesta ordem.
QList<ProjectTemplate> all();

// Projeto novo do modelo; chave desconhecida dá o preset vazio.
Project create(const QString &key);

} // namespace ProjectTemplates
} // namespace take
