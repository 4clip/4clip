#pragma once

#include <QColor>
#include <QDateTime>
#include <QString>

// Estilo do painel (panel.html do Meu Hinário): como uma tela de texto é desenhada. Vem da
// configuração de apresentação da conta no Meu Hinário (`/api/v1/presentation-settings`), mas
// serve a qualquer plugin do 4clip que desenhe texto em tela cheia ou lower third.
namespace fourclip::plugincommon {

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

} // namespace fourclip::plugincommon
