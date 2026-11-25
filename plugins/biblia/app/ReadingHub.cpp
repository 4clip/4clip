#include "ReadingHub.h"

#include "Actions.h"
#include "BibleState.h"
#include "LoadedVersions.h"
#include "PluginHost.h"
#include "ReadingMaps.h"

#include <optional>

namespace fourclip::biblia {

ReadingHub::ReadingHub(plugin::PluginHost *host, LoadedVersions *versions, const BibleStore *store,
    const QString &framesDir, QObject *parent)
    : QObject(parent)
    , m_host(host)
    , m_view(PassageText(versions, store))
    , m_output(host, versions, m_view, framesDir)
    , m_events(host)
    , m_queue(new PassageQueueModel(this))
    , m_verses(new VerseListModel(this))
{
    m_events.remember(m_reading);
    connect(versions, &LoadedVersions::loaded, this, [this] { redrawAll(); });
    connect(versions, &LoadedVersions::failed, this, [this](const QString &id) {
        m_output.markFailed(id);
        redrawAll();
    });
}

QVariantMap ReadingHub::current() const
{
    return ReadingMaps::current(m_view, m_reading, m_bindings.styleOf(targetOf(NoInput)));
}

void ReadingHub::setWindowOpen(bool open)
{
    if (m_windowOpen == open)
        return;
    m_windowOpen = open;
    emit windowOpenChanged();
}

InputId ReadingHub::targetOf(InputId input) const
{
    return m_bindings.targetOf(input, m_host->inputsOnAir());
}

// A leitura vem do primeiro input da grade que guardou uma; o que o "Adicionar input" pediu é
// aplicado uma vez e sai do estado no commit.
void ReadingHub::syncInputs()
{
    for (InputId gone : m_bindings.reset(m_host->inputs()))
        m_output.forget(gone);
    if (const std::optional<BibleReading> saved = m_bindings.savedReading())
        m_reading = *saved;
    else if (m_bindings.isEmpty())
        m_reading = BibleReading();
    m_events.remember(m_reading); // o que já estava no preset não é mudança
    m_bindings.applyDraftAdds(m_reading);
    commit();
}

void ReadingHub::versionsChanged()
{
    m_output.forgetFailures();
    redrawAll();
}

bool ReadingHub::runAction(const QString &actionId, InputId input)
{
    if (actionId == Actions::OpenWindow) {
        setWindowOpen(!m_windowOpen);
        return true;
    }
    const InputId target = targetOf(input);
    if (target == NoInput)
        return false;
    if (actionId == Actions::Next || actionId == Actions::Previous)
        return step(target, actionId == Actions::Next ? +1 : -1);
    if (actionId == Actions::Present || actionId == Actions::Stop || actionId == Actions::Toggle)
        return setVisible(actionId);
    bool done = false;
    if (actionId == Actions::NextPassage || actionId == Actions::PreviousPassage)
        done = m_reading.openQueued(actionId == Actions::NextPassage ? +1 : -1);
    else if (actionId == Actions::First)
        done = m_reading.first(m_view.screensFor(m_bindings.styleOf(target), m_reading));
    if (done)
        commit();
    return done;
}

bool ReadingHub::presentPassage(const Passage &passage, int verse)
{
    if (!hasInputs() || !acceptsPassage(passage) || !m_reading.open(passage, true))
        return false;
    if (verse > passage.start)
        m_reading.jumpToVerse(verse); // fora da passagem: fica no começo
    commit();
    return true;
}

bool ReadingHub::present(const QVariantMap &passage)
{
    return presentPassage(Passage::fromMap(passage), passage.value(QStringLiteral("verse")).toInt());
}

QString ReadingHub::refusal(const QVariantMap &passage) const
{
    if (!hasInputs())
        return tr("Adicione um input Bíblia ao preset para apresentar e montar a fila.");
    if (!acceptsPassage(Passage::fromMap(passage)))
        return tr("Esta passagem não tem texto na versão escolhida neste computador. Confira a versão nas Configurações › Plugins › Bíblia.");
    return {};
}

// Já na fila: nada muda, e conta como feito (o operador pediu o que já é verdade).
bool ReadingHub::enqueuePassage(const Passage &passage)
{
    if (!hasInputs() || !acceptsPassage(passage) || m_reading.enqueue(passage) < 0)
        return false;
    commit();
    return true;
}

bool ReadingHub::openQueued(int index)
{
    if (index < 0 || index >= m_reading.queue().size())
        return false; // índice velho do QML (a fila mudou pela API)
    const Passage passage = m_reading.queue().at(index);
    if (!passage.isValid() || !m_reading.open(passage, m_reading.visible()))
        return false;
    commit();
    return true;
}

bool ReadingHub::removeQueued(int index)
{
    if (!m_reading.removeFromQueue(index))
        return false;
    commit();
    return true;
}

// Para a mesma posição, dentro da fila, dá certo sem mudar nada.
bool ReadingHub::moveQueued(int from, int to)
{
    if (from == to)
        return from >= 0 && from < m_reading.queue().size();
    if (!m_reading.moveInQueue(from, to))
        return false;
    commit();
    return true;
}

// Como um clique na lista de versículos da aba: vai ao versículo e mostra.
bool ReadingHub::jumpTo(InputId input, int verse)
{
    if (!m_bindings.contains(input) || !m_reading.jumpToVerse(verse))
        return false;
    m_reading.setVisible(true);
    commit();
    return true;
}

QVariantMap ReadingHub::inputView(int inputId) const
{
    if (!m_bindings.contains(inputId))
        return {};
    return ReadingMaps::inputView(m_view, m_reading, m_bindings.styleOf(inputId));
}

void ReadingHub::setInputStyle(int inputId, const QVariantMap &style)
{
    if (!m_bindings.contains(inputId))
        return;
    m_bindings.setStyle(inputId, DisplayStyle::fromMap(style));
    commit();
}

// Oculta, a primeira seta para a frente só mostra a tela onde parou (BibleReading::step).
bool ReadingHub::step(InputId input, int delta)
{
    if (!m_reading.step(delta, m_view.screensFor(m_bindings.styleOf(input), m_reading)))
        return false;
    commit();
    return true;
}

bool ReadingHub::setVisible(const QString &actionId)
{
    if (!m_reading.passage().isValid())
        return false;
    m_reading.setVisible(actionId == Actions::Toggle ? !m_reading.visible() : actionId == Actions::Present);
    commit();
    return true;
}

// Versão em memória: a faixa tem que existir nela; ainda carregando: basta estar baixada.
bool ReadingHub::acceptsPassage(const Passage &passage) const
{
    const PassageText &text = m_view.text();
    if (!passage.isValid())
        return false;
    if (text.version(passage.version))
        return !text.verses(passage).isEmpty();
    return text.isInstalled(passage.version);
}

// Guarda o estado em todos os inputs Bíblia e redesenha.
void ReadingHub::commit()
{
    for (InputId input : m_bindings.order())
        m_host->setInputState(input, m_bindings.binding(input).toState(m_reading));
    redrawAll();
}

void ReadingHub::redrawAll()
{
    m_events.observe(m_reading, m_view.text());
    for (InputId input : m_bindings.order())
        m_output.redraw(input, m_bindings.styleOf(input), m_reading);
    publishState();
    m_queue->setRows(PassageQueueModel::rowsOf(m_reading, m_view.text()));
    refreshVerses();
    ++m_revision;
    emit changed();
}

// Mesma passagem: só as linhas cujo `current` mudou avisam (dataChanged).
void ReadingHub::refreshVerses()
{
    const QList<Verse> verses = m_view.text().verses(m_reading.passage());
    m_verses->setVerses(verses);
    if (verses.isEmpty())
        m_verses->setRange(0, 0, 0);
    else
        m_verses->setRange(verses.constFirst().number, verses.constLast().end, m_reading.verse());
}

void ReadingHub::publishState()
{
    const InputId input = m_bindings.first();
    if (input == NoInput) {
        m_host->publishState(BibleState::Key, {});
        return;
    }
    const BibleState::Source source{input, &m_reading, m_view.screensFor(m_bindings.styleOf(input), m_reading)};
    m_host->publishState(BibleState::Key, BibleState::of(source, m_view.text()));
}

} // namespace fourclip::biblia
