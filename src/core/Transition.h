#pragma once

#include <QString>
#include <QStringList>
#include <QVariantMap>

#include <optional>

namespace take {

// Valores novos sempre no fim: os enums abaixo são gravados em presets (pelo nome) e
// reordenar quebraria a compatibilidade de quem os guarda como número (API, atalhos).
enum class TransitionKind {
    Cut,
    Fade,
    Merge,
    Wipe,
    Stinger,
};

// De onde a imagem nova entra no Wipe. Left = entra pela esquerda (varre da esquerda para a
// direita), como o Wipe padrão do Take.
enum class WipeDirection {
    Left,
    Right,
    Up,
    Down,
};

// Como o ponto de corte do stinger é contado: tempo desde o início do vídeo ou fração dele.
enum class CutPointUnit {
    Milliseconds,
    Percent,
};

// Stinger: um vídeo com transparência passa por cima e, no ponto de corte, o program troca
// por baixo dele. A trilha opcional toca no Master junto com o vídeo.
struct StingerSettings
{
    static constexpr int MaxCutPointMs = 60000;
    static constexpr int MaxCutPointPercent = 100;
    static constexpr int DefaultCutPointPercent = 50;
    static constexpr int DefaultCutPointMs = 500; // metade de um stinger de 1 s, o mais comum

    QString videoPath; // vídeo com alfa (.mov ProRes 4444, .webm VP9...)
    CutPointUnit cutPointUnit = CutPointUnit::Percent;
    int cutPoint = DefaultCutPointPercent;
    QString audioPath; // vazio: só o som do próprio vídeo, se houver

    bool hasVideo() const { return !videoPath.isEmpty(); }
    bool operator==(const StingerSettings &) const = default;

    // Ponto de corte dentro dos limites da unidade.
    StingerSettings normalized() const;
    // Valor padrão do ponto de corte na unidade (o número de outra unidade não faz sentido nela).
    static int defaultCutPoint(CutPointUnit unit);
    // Chaves: video, cutPointUnit ("ms" | "percent"), cutPoint, audio.
    QVariantMap toMap() const;
    static StingerSettings fromMap(const QVariantMap &map);
};

// Uma transição configurada: o que um botão do painel (ou um input) roda ao ir para o ar.
struct TransitionSpec
{
    static constexpr int MinDurationMs = 100;
    static constexpr int MaxDurationMs = 10000;
    static constexpr int DefaultDurationMs = 500;

    TransitionKind kind = TransitionKind::Fade;
    // Cut: sempre 0. Stinger: a duração efetiva vem do vídeo; esta vale se ele cair para Fade.
    int durationMs = DefaultDurationMs;
    WipeDirection wipeDirection = WipeDirection::Left; // só Wipe
    StingerSettings stinger;                           // só Stinger

    bool operator==(const TransitionSpec &) const = default;

    static TransitionSpec cut();
    static TransitionSpec of(TransitionKind kind, int durationMs);

    // Valores dentro dos limites: Cut com duração 0, as outras entre Min e MaxDurationMs.
    TransitionSpec normalized() const;
    // Chaves: kind ("Fade"...), durationMs, wipeDirection ("left"...), stinger (mapa).
    // fromMap tolera campos faltando ou inválidos (ficam com o padrão) e normaliza.
    QVariantMap toMap() const;
    static TransitionSpec fromMap(const QVariantMap &map);
};

namespace Transitions {

// Nomes estáveis do vMix ("Cut", "Fade", "Merge", "Wipe", "Stinger"): não são traduzidos,
// vão para o preset, atalhos e API.
QString kindName(TransitionKind kind);
std::optional<TransitionKind> kindFromName(const QString &name); // sem diferenciar maiúsculas
QStringList kindNames();

// "left", "right", "up", "down".
QString directionName(WipeDirection direction);
std::optional<WipeDirection> directionFromName(const QString &name);
QStringList directionNames();

// "ms", "percent".
QString cutPointUnitName(CutPointUnit unit);
std::optional<CutPointUnit> cutPointUnitFromName(const QString &name);

// Transição própria de um input: mapa vazio = usa a padrão.
QVariantMap optionalToMap(const std::optional<TransitionSpec> &spec);
std::optional<TransitionSpec> optionalFromMap(const QVariantMap &map);

} // namespace Transitions
} // namespace take
