#include "MatchHub.h"

#include "MatchCommands.h"
#include "PlacarTexts.h"
#include "PluginHost.h"
#include "ScoreboardState.h"

#include <QDir>

#include <utility>

namespace take::placar {

namespace {

constexpr qint64 SecondMs = 1000;

QString uidOf(const QVariantMap &game)
{
    return game.value(QStringLiteral("uid")).toString();
}

} // namespace

MatchHub::MatchHub(plugin::PluginHost *host, const QString &framesDir, ClockSource clock, QObject *parent)
    : QObject(parent)
    , m_host(host)
    , m_editor(std::move(clock))
    , m_output(host, framesDir)
    , m_events(host)
    , m_recovery(QDir(host->storagePath()).filePath(RecoveryFile))
{
    Q_ASSERT(m_host);
    connect(&m_ticker, &ClockTicker::ticked, this, &MatchHub::tick);
}

ScoreboardView MatchHub::view() const
{
    return PlacarTexts::viewOf(m_editor.match(), m_editor.nowMs());
}

InputId MatchHub::targetOf(InputId input) const
{
    if (input != NoInput)
        return contains(input) ? input : NoInput;
    for (InputId onAir : m_host->inputsOnAir()) {
        if (contains(onAir))
            return onAir;
    }
    return m_bindings.first();
}

// O jogo vem do input com a maior revisão; o que o "Adicionar input" pediu só vale quando o
// preset ainda não tem jogo. Abrir o preset não é mudança: sem revisão nova, sem evento.
void MatchHub::syncInputs()
{
    for (InputId gone : m_bindings.reset(m_host->inputs()))
        m_output.forget(gone);
    if (m_bindings.isEmpty()) {
        release();
        return;
    }
    loadGame();
    saveStates();
    const ScoreboardView now = view();
    redrawAll(now);
    publishState(now);
    updateTicker();
    emit changed();
}

bool MatchHub::runAction(const QString &actionId, InputId input)
{
    if (targetOf(input) == NoInput)
        return false;
    return edit([&](MatchEditor &editor) { return MatchCommands::run(editor, actionId); });
}

bool MatchHub::runActionWith(const QString &actionId, InputId input, const QVariantMap &params)
{
    if (targetOf(input) == NoInput)
        return false;
    return edit([&](MatchEditor &editor) { return MatchCommands::runWith(editor, actionId, params); });
}

bool MatchHub::edit(const std::function<Change(MatchEditor &)> &operation)
{
    if (!m_hasMatch)
        return false;
    const Change change = operation(m_editor);
    commit(change);
    return change != Change::None;
}

void MatchHub::setLook(InputId input, const ScoreboardLook &look)
{
    if (!contains(input) || m_bindings.lookOf(input) == look)
        return;
    m_bindings.setLook(input, look);
    m_host->setInputState(input, m_bindings.binding(input).toState(m_gameMap));
    if (m_hasMatch)
        m_output.show(input, view(), look);
    emit changed();
}

void MatchHub::tick()
{
    if (!m_hasMatch)
        return;
    if (const Change stopped = m_editor.settle(); stopped != Change::None) {
        commit(stopped); // regressivo chegou a 0:00
        return;
    }
    if (shownSecond() == m_shownSecond)
        return;
    m_shownSecond = shownSecond();
    const ScoreboardView now = view();
    for (InputId input : m_bindings.order())
        m_output.tick(input, now, m_bindings.lookOf(input));
    emit clockTicked();
}

void MatchHub::retranslate()
{
    if (!m_hasMatch)
        return;
    const ScoreboardView now = view();
    redrawAll(now);
    publishState(now);
    emit changed();
    if (hasResumeNotice())
        emit resumeNoticeChanged(); // os textos do aviso no idioma novo
}

bool MatchHub::resolveResume(ResumeChoice choice)
{
    const ResumeOffer offer = m_offer;
    const bool primary = choice == ResumeChoice::Primary;
    switch (offer.kind) {
    case ResumeOffer::Kind::None: return false;
    case ResumeOffer::Kind::Newer:
        if (primary)
            return useNewer(offer);
        setOffer(ResumeNotice::runningClock(m_gameMap, m_editor.wallMs())); // o do preset, ainda sem commit
        return true;
    case ResumeOffer::Kind::Running:
        if (!primary)
            return addStoppedTime(offer);
        setOffer({}); // continua do tempo gravado, parado
        return true;
    }
    return false;
}

// Mantém o jogo em memória quando ele continua no preset (input novo, renomeado, apagado com
// outro sobrando): o relógio que corre não para. Outro jogo (preset aberto) volta com o relógio
// parado (MatchMap). Sem jogo no preset: o do formulário, ou o padrão (modelo "Evento esportivo").
void MatchHub::loadGame()
{
    const QVariantMap saved = m_bindings.newestGame();
    const QString current = m_hasMatch ? m_editor.match().uid() : QString();
    if (!current.isEmpty() && m_bindings.carriesGame(current) && (saved.isEmpty() || uidOf(saved) == current))
        return;
    if (!saved.isEmpty()) {
        m_editor.load(Match::fromMap(saved));
        m_gameMap = saved;
        m_hasMatch = true;
        setOffer(ResumeNotice::onOpen(saved, m_recovery.find(uidOf(saved)), m_editor.wallMs()));
        return;
    }
    const std::optional<DraftGame> draft = m_bindings.firstDraft();
    startGame(draft ? Match(draft->setup, PlacarTexts::withDefaults(draft->teams))
                    : Match({}, PlacarTexts::withDefaults({})));
}

// Jogo novo (uid novo do Match): revisão 1, já gravado.
void MatchHub::startGame(const Match &game)
{
    m_editor.load(game);
    m_editor.setRevision(1);
    m_gameMap = m_editor.match().toMap(m_editor.nowMs(), m_editor.wallMs());
    m_hasMatch = true;
    setOffer({});
}

// Sem input Placar: solta o jogo e para o tique (o que foi feito ficou nos inputs que saíram).
void MatchHub::release()
{
    m_hasMatch = false;
    m_gameMap.clear();
    m_editor.load(Match());
    m_shownSecond = -1;
    m_ticker.stop();
    setOffer({});
    m_host->publishState(ScoreboardState::Key, {});
    emit changed();
}

void MatchHub::commit(Change change)
{
    if (change == Change::None)
        return;
    m_editor.setRevision(m_editor.match().revision() + 1);
    m_gameMap = m_editor.match().toMap(m_editor.nowMs(), m_editor.wallMs());
    saveStates();
    m_recovery.save(m_gameMap, m_editor.wallMs());
    setOffer({}); // mexer no jogo responde ao aviso de retomada
    const ScoreboardView now = view();
    redrawAll(now);
    publishState(now);
    m_events.publish(change, now);
    updateTicker();
    emit changed();
}

// O mesmo `game` em todos os inputs; o rascunho do formulário sai aqui. Estado igual ao que o
// input já tem não muda o preset (o host compara).
void MatchHub::saveStates()
{
    for (InputId input : m_bindings.order())
        m_host->setInputState(input, m_bindings.binding(input).toState(m_gameMap));
}

void MatchHub::redrawAll(const ScoreboardView &scoreboard)
{
    const QString status = PlacarTexts::status(scoreboard);
    for (InputId input : m_bindings.order()) {
        m_output.show(input, scoreboard, m_bindings.lookOf(input));
        m_host->setInputStatus(input, status);
    }
    m_shownSecond = shownSecond();
}

void MatchHub::publishState(const ScoreboardView &scoreboard)
{
    const ScoreboardState::Source source {targetOf(NoInput), &m_editor.match(), &scoreboard, m_editor.wallMs()};
    m_host->publishState(ScoreboardState::Key, ScoreboardState::of(source));
}

void MatchHub::updateTicker()
{
    if (m_hasMatch && m_editor.match().clock().running())
        m_ticker.start();
    else
        m_ticker.stop();
}

qint64 MatchHub::shownSecond() const
{
    return m_editor.match().clockDisplayMs(m_editor.nowMs()) / SecondMs;
}

void MatchHub::setOffer(const ResumeOffer &offer)
{
    const bool had = hasResumeNotice();
    m_offer = offer;
    if (had || hasResumeNotice())
        emit resumeNoticeChanged();
}

// O jogo do recovery.json no lugar do do preset: commit com a revisão dele + 1 (vai a todos os
// inputs e ao preset), depois a pergunta do relógio, se ele corria quando foi gravado.
bool MatchHub::useNewer(const ResumeOffer &offer)
{
    m_editor.load(Match::fromMap(offer.newer));
    commit(Change::Resume);
    setOffer(ResumeNotice::runningClock(offer.newer, m_editor.wallMs()));
    return true;
}

// Soma ao relógio (parado) o tempo entre a gravação e agora; o Desfazer volta.
bool MatchHub::addStoppedTime(const ResumeOffer &offer)
{
    setOffer({});
    const qint64 delta = ResumeNotice::catchUpMs(offer, m_editor.match());
    edit([&](MatchEditor &editor) { return editor.adjustClock(delta); });
    return true;
}

} // namespace take::placar
