#pragma once

#include "PanelStyle.h"

#include <QColor>
#include <QDateTime>
#include <QList>
#include <QString>

// Tipos de dados do Meu Hinário como o plugin os usa. Espelham a API
// (`/api/v1/hymnals`, `/api/v1/hymns`, `/api/v1/presentation-settings`); a conversão de/para
// JSON fica em library/ (ApiJson). Nada aqui depende do 4clip.
namespace fourclip::meuhinario {

struct Hymnal
{
    int id = 0;
    QString name;
    QString title;
    int hymnCount = 0;
    bool personal = false; // hinário do próprio usuário (user_id preenchido)

    bool operator==(const Hymnal &) const = default;
};

struct Hymn
{
    int id = 0;
    int number = 0;
    int position = 0; // ordem no repertório (0 = usar o número)
    QString name;
    QString lyric;    // estrofes separadas por linha vazia; refrão com linhas começando por '*'
    int hymnalId = 0;
    QString hymnalName;
    bool favorite = false;
    bool personal = false;
    QDateTime updatedAt;

    bool operator==(const Hymn &) const = default;
};

// Appearance e PresentationSetting moram em plugins/common (PanelStyle.h): o desenho da tela é
// o mesmo nos plugins do 4clip que usam o panel.html.
using plugincommon::Appearance;
using plugincommon::PresentationSetting;

} // namespace fourclip::meuhinario
