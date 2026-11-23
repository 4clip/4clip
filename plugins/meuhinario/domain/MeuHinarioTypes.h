#pragma once

#include <QColor>
#include <QDateTime>
#include <QList>
#include <QString>

// Tipos de dados do Meu Hinário como o plugin os usa. Espelham a API
// (`/api/v1/hymnals`, `/api/v1/hymns`, `/api/v1/presentation-settings`); a conversão de/para
// JSON fica em library/ (ApiJson). Nada aqui depende do Take.
namespace take::meuhinario {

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

// `appearance` da configuração de apresentação (resources/js/lib/appearance.ts no Meu Hinário).
struct Appearance
{
    enum class Position { Top, Center, Bottom };
    enum class Align { Left, Center, Right };

    QColor backgroundColor = QColor(0x14, 0x29, 0x21);
    bool backgroundImage = false; // backgroundType == "image"
    bool backgroundContain = false; // backgroundFit == "contain" (senão cover)
    Position backgroundPosition = Position::Center;
    bool boxEnabled = false;
    QColor boxColor = Qt::black;
    int boxOpacity = 70;   // 0–100
    int boxWidth = 90;     // % da largura, 30–100
    int boxPadding = 32;   // px em 1920
    Position boxPosition = Position::Center;
    QColor borderColor = Qt::white;
    int borderWidth = 0;   // px em 1920
    int borderRadius = 8;  // px em 1920
    Align textAlign = Align::Center;
    bool textShadow = false;

    bool operator==(const Appearance &) const = default;
};

// Configuração de apresentação da conta (hymn_presentation_settings).
struct PresentationSetting
{
    enum class Style { Fullscreen, LowerThird }; // theme_font: full_page / bottom_page

    int id = 0;
    QString name;
    bool isDefault = false;
    Style style = Style::Fullscreen;
    QColor lyricColor = Qt::white;
    QColor chorusColor = QColor(0xDF, 0xD2, 0x09);
    int fontSize = 64;          // px em 1920 (o texto encolhe para caber)
    int linesPerSlide = 2;      // 1–6
    bool hasAppearance = false; // sem appearance: desenho padrão do panel.html
    Appearance appearance;
    bool hasBackgroundImage = false;
    QString backgroundImageFile; // arquivo local já baixado (cache); vazio se não há
    QDateTime updatedAt;
    bool removed = false; // sumiu da conta; cópia local só para quem já a usava (nunca vem da API)

    bool operator==(const PresentationSetting &) const = default;
};

} // namespace take::meuhinario
