#pragma once

#include "FakeHost.h"
#include "MatchHub.h"
#include "MatchMap.h"
#include "PlacarPlugin.h"

#include <QSignalSpy>

#include <memory>

// Montagem comum dos testes do app/ do Placar: FakeHost com inputs "scoreboard", o MatchHub com
// um relógio de mentira (`now` monotônico e `wall` da época, mudados à mão) e atalhos para o
// estado dos inputs. Não copie nem mova: o relógio aponta para os campos.
namespace fourclip::placar::test {

inline constexpr qint64 SampleWallMs = 1764531671000; // 30/11/2025 19:41 UTC

// O que o ScoreboardForm.qml grava em settings.state.
inline QVariantMap draftState(const QString &sport = QStringLiteral("football"))
{
    const QVariantMap setup = SportRules::defaultsFor(SportKeys::sportOf(sport).value_or(Sport::Football)).toMap();
    return {{QStringLiteral("setup"), setup},
            {QStringLiteral("home"),
             QVariantMap {{QStringLiteral("name"), QStringLiteral("Mocidade Sede")},
                          {QStringLiteral("short"), QStringLiteral("SED")},
                          {QStringLiteral("color"), QStringLiteral("#D92D20")}}},
            {QStringLiteral("away"),
             QVariantMap {{QStringLiteral("name"), QStringLiteral("Mocidade Vila Nova")},
                          {QStringLiteral("short"), QStringLiteral("VNV")},
                          {QStringLiteral("color"), QStringLiteral("#1D4ED8")}}},
            {QStringLiteral("layout"), QStringLiteral("bar")},
            {QStringLiteral("corner"), QStringLiteral("topLeft")}};
}

struct HubFixture
{
    plugincommon::test::FakeHost host;
    qint64 now = 1000;
    qint64 wall = SampleWallMs;
    std::unique_ptr<MatchHub> hub;

    HubFixture()
    {
        host.inputType = PlacarPlugin::ScoreboardType;
        restart();
    }
    HubFixture(const HubFixture &) = delete;
    HubFixture &operator=(const HubFixture &) = delete;

    // Hub novo (como o plugin ativado de novo): lê o recovery.json da pasta do host outra vez.
    void restart() { hub = std::make_unique<MatchHub>(&host, parts(), clock()); }

    MatchHub::Parts parts()
    {
        MatchHub::Parts made;
        made.output = std::make_unique<ScoreboardOutput>(&host, host.storagePath() + QStringLiteral("/frames"));
        made.resume = std::make_unique<ResumeFlow>(std::make_unique<RecoveryStore>(recoveryPath()));
        return made;
    }

    QString recoveryPath() const { return host.storagePath() + QLatin1Char('/') + RecoveryStore::FileName; }

    ClockSource clock()
    {
        return ClockSource {[this] { return now; }, [this] { return wall; }};
    }

    // Input novo no preset (como o "Adicionar input" ou o preset aberto) e o aviso ao hub.
    void addInput(InputId id, const QVariantMap &state = {})
    {
        host.addInput(id, state);
        hub->syncInputs();
    }

    void removeInput(InputId id)
    {
        host.refs.removeIf([id](const plugin::InputRef &ref) { return ref.id == id; });
        hub->syncInputs();
    }

    QVariantMap stateOf(InputId id) const
    {
        for (const plugin::InputRef &ref : host.refs) {
            if (ref.id == id)
                return ref.state;
        }
        return {};
    }

    QVariantMap gameOf(InputId id) const { return stateOf(id).value(QStringLiteral("game")).toMap(); }

    int points(Side side) const { return hub->match().score(side).points; }

    bool run(const QString &actionId, const QVariantMap &params = {})
    {
        return params.isEmpty() ? hub->runAction(actionId, NoInput) : hub->runActionWith(actionId, NoInput, params);
    }
};

// Um jogo gravado como no preset (o `game` do estado de um input).
inline QVariantMap savedGame(int homePoints, qint64 revision, bool running = false)
{
    Match match(SportRules::defaultsFor(Sport::Football),
                {Team {QStringLiteral("Sede"), QStringLiteral("SED"), QColor()},
                 Team {QStringLiteral("Vila"), QStringLiteral("VNV"), QColor()}});
    match.setPoints(Side::Home, homePoints);
    match.setRevision(revision);
    if (running)
        match.startClock(0);
    return match.toMap(60 * 1000, SampleWallMs); // correndo: relógio em 1:00; parado: 0:00
}

} // namespace fourclip::placar::test
