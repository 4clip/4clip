#include "PresentationHub.h"

#include "Actions.h"
#include "HymnBrowser.h"
#include "HymnFrame.h"
#include "HymnalState.h"
#include "PluginHost.h"

#include <QCoreApplication>

#include <algorithm>

namespace fourclip::meuhinario {

namespace {

QVariantMap hymnView(const Hymn &hymn)
{
    return {{QStringLiteral("id"), hymn.id},
            {QStringLiteral("number"), hymn.number},
            {QStringLiteral("name"), hymn.name},
            {QStringLiteral("hymnalName"), hymn.hymnalName}};
}

} // namespace

PresentationHub::PresentationHub(plugin::PluginHost *host, HymnSource *source, LibraryStore *store,
                                 const QString &framesDir, QObject *parent)
    : QObject(parent)
    , m_host(host)
    , m_source(source)
    , m_store(store)
    , m_known(store)
    , m_output(host, framesDir)
    , m_events(host)
{
}

QVariantList PresentationHub::queue() const
{
    QVariantList result;
    const Presentation show = m_presentations.value(mainPresentation());
    for (int index = 0; index < show.queue().size(); ++index) {
        const int id = show.queue().at(index);
        QVariantMap item = m_store->hymn(id) ? hymnView(*m_store->hymn(id)) : QVariantMap{{QStringLiteral("id"), id}};
        item.insert(QStringLiteral("index"), index);
        item.insert(QStringLiteral("current"), id == show.hymn().id);
        result.append(item);
    }
    return result;
}

QVariantMap PresentationHub::current() const
{
    const Presentation show = m_presentations.value(mainPresentation());
    if (show.hymn().id <= 0)
        return {};
    QVariantMap view = hymnView(show.hymn());
    view.insert(QStringLiteral("visible"), show.visible());
    return view;
}

void PresentationHub::setWindowOpen(bool open)
{
    if (m_windowOpen == open)
        return;
    m_windowOpen = open;
    emit windowOpenChanged();
}

void PresentationHub::syncInputs()
{
    const QList<plugin::InputRef> refs = m_host->inputs();
    for (InputId gone : m_bindings.keys()) {
        if (std::none_of(refs.cbegin(), refs.cend(), [gone](const plugin::InputRef &ref) { return ref.id == gone; }))
            m_output.forget(gone);
    }
    m_order.clear();
    m_bindings.clear();
    for (const plugin::InputRef &ref : refs) {
        m_order.append(ref.id);
        m_bindings.insert(ref.id, InputBinding::fromState(ref.state));
    }
    m_events.reset(); // o que já estava no preset não é troca de hino
    adoptPresentations(refs);
    m_events.rememberAll(m_presentations);
    applyFirstHymns(refs);
    for (const QString &presentation : m_presentations.keys())
        commit(presentation);
    publishState(); // sem nenhum input Hinário, o state da API perde o "hymnal"
}

void PresentationHub::redrawAll()
{
    m_known.forget();
    publishState();
    for (InputId input : std::as_const(m_order))
        redraw(input);
    ++m_revision;
    emit changed();
}

bool PresentationHub::runAction(const QString &actionId, InputId input)
{
    if (actionId == Actions::OpenWindow) {
        setWindowOpen(!m_windowOpen);
        return true;
    }
    const InputId target = targetOf(input);
    if (target == NoInput)
        return false;
    const QString presentation = m_bindings.value(target).presentation;
    Presentation &show = m_presentations[presentation];
    if (actionId == Actions::Next || actionId == Actions::Previous)
        return step(target, actionId == Actions::Next ? +1 : -1);
    if (actionId == Actions::NextHymn || actionId == Actions::PreviousHymn)
        return changeHymn(target, actionId == Actions::NextHymn ? +1 : -1);
    if (actionId == Actions::Present || actionId == Actions::Stop || actionId == Actions::Toggle) {
        const bool visible = actionId == Actions::Toggle ? !show.visible() : actionId == Actions::Present;
        show.setVisible(visible && show.hymn().id > 0);
    } else if (actionId == Actions::First) {
        show.first();
    } else {
        return false;
    }
    commit(presentation);
    return true;
}

QVariantMap PresentationHub::inputView(int inputId) const
{
    if (!m_bindings.contains(inputId))
        return {};
    const InputBinding binding = m_bindings.value(inputId);
    const Presentation show = m_presentations.value(binding.presentation);
    const int lines = linesFor(inputId);
    const PresentationSetting setting = settingFor(binding.settingId);
    return {{QStringLiteral("settingId"), setting.id},
            {QStringLiteral("settingRemoved"), setting.removed},
            {QStringLiteral("transparentBackground"), binding.transparentBackground},
            {QStringLiteral("presentation"), binding.presentation},
            {QStringLiteral("hymn"), show.hymn().id > 0 ? hymnView(show.hymn()) : QVariantMap()},
            {QStringLiteral("visible"), show.visible()},
            {QStringLiteral("index"), show.slideIndex(lines)},
            {QStringLiteral("count"), show.slideCount(lines)},
            {QStringLiteral("canPrevious"), show.canStep(-1, lines)},
            {QStringLiteral("canNext"), show.canStep(+1, lines)},
            {QStringLiteral("canFirst"), show.canFirst(lines)},
            {QStringLiteral("linesPerSlide"), lines},
            {QStringLiteral("slides"), slidesView(inputId)}};
}

void PresentationHub::setInputSetting(int inputId, int settingId)
{
    if (!m_bindings.contains(inputId))
        return;
    m_bindings[inputId].settingId = settingId;
    commit(m_bindings.value(inputId).presentation);
}

void PresentationHub::setInputTransparent(int inputId, bool transparent)
{
    if (!m_bindings.contains(inputId) || m_bindings.value(inputId).transparentBackground == transparent)
        return;
    m_bindings[inputId].transparentBackground = transparent;
    commit(m_bindings.value(inputId).presentation);
}

void PresentationHub::jump(int inputId, int verse, int offset)
{
    if (!m_bindings.contains(inputId))
        return;
    const QString presentation = m_bindings.value(inputId).presentation;
    Presentation &show = m_presentations[presentation];
    show.jumpTo(verse, offset);
    show.setVisible(true);
    commit(presentation);
}

void PresentationHub::presentHymn(int hymnId)
{
    presentHymnIn(mainPresentation(), hymnId);
}

void PresentationHub::presentHymnIn(const QString &presentation, int hymnId)
{
    if (presentation.isEmpty())
        return;
    m_presentations[presentation].enqueue(hymnId);
    loadHymn(presentation, hymnId, 0);
}

void PresentationHub::enqueue(int hymnId)
{
    enqueueIn(mainPresentation(), hymnId);
}

void PresentationHub::enqueueIn(const QString &presentation, int hymnId)
{
    if (presentation.isEmpty() || !m_presentations[presentation].enqueue(hymnId))
        return;
    // Guarda no cache (sem internet depois) e completa a fila do state com título e número.
    m_source->fetch(hymnId, this, [this](std::optional<Hymn> hymn) {
        if (!hymn)
            return;
        m_known.remember(*hymn);
        publishState();
    });
    commit(presentation);
}

void PresentationHub::moveInQueue(int from, int to)
{
    moveInQueueIn(mainPresentation(), from, to);
}

void PresentationHub::removeFromQueue(int index)
{
    removeFromQueueIn(mainPresentation(), index);
}

bool PresentationHub::removeFromQueueIn(const QString &presentation, int index)
{
    if (presentation.isEmpty() || !m_presentations.contains(presentation) || !m_presentations[presentation].remove(index))
        return false;
    commit(presentation);
    return true;
}

bool PresentationHub::moveInQueueIn(const QString &presentation, int from, int to)
{
    if (presentation.isEmpty() || !m_presentations.contains(presentation))
        return false;
    Presentation &show = m_presentations[presentation];
    if (from == to)
        return from >= 0 && from < show.queue().size();
    if (!show.move(from, to))
        return false;
    commit(presentation);
    return true;
}

InputId PresentationHub::targetOf(InputId input) const
{
    if (input != NoInput)
        return m_bindings.contains(input) ? input : NoInput;
    const QList<InputId> onAir = m_host->inputsOnAir();
    if (!onAir.isEmpty())
        return onAir.constFirst();
    return m_order.value(0, NoInput);
}

QString PresentationHub::mainPresentation() const
{
    if (m_presentations.contains(InputBinding::MainPresentation))
        return InputBinding::MainPresentation;
    return m_order.isEmpty() ? QString() : m_bindings.value(m_order.constFirst()).presentation;
}

PresentationSetting PresentationHub::settingFor(int settingId) const
{
    const QList<PresentationSetting> settings = m_store->settings();
    for (const PresentationSetting &setting : settings) {
        if (setting.id == settingId)
            return setting;
    }
    // Id exato vale mesmo removido (o visual no ar não muda sozinho); o resto, só entre as da conta.
    const auto fallback = std::find_if(settings.cbegin(), settings.cend(),
        [](const PresentationSetting &setting) { return setting.isDefault && !setting.removed; });
    if (fallback != settings.cend())
        return *fallback;
    const auto first = std::find_if(settings.cbegin(), settings.cend(),
        [](const PresentationSetting &setting) { return !setting.removed; });
    return first != settings.cend() ? *first : PresentationSetting{};
}

int PresentationHub::linesFor(InputId input) const
{
    return settingFor(m_bindings.value(input).settingId).linesPerSlide;
}

bool PresentationHub::step(InputId input, int delta)
{
    const QString presentation = m_bindings.value(input).presentation;
    Presentation &show = m_presentations[presentation];
    if (show.hymn().id <= 0)
        return false;
    const bool wasHidden = !show.visible();
    show.setVisible(true);
    // Letra oculta: a primeira seta só mostra a tela onde parou.
    const bool moved = wasHidden || show.step(delta, linesFor(input));
    commit(presentation);
    return moved;
}

bool PresentationHub::changeHymn(InputId input, int delta)
{
    const QString presentation = m_bindings.value(input).presentation;
    const int hymnId = m_presentations.value(presentation).neighbour(delta);
    if (hymnId <= 0)
        return false;
    loadHymn(presentation, hymnId, 0);
    return true;
}

// Troca o hino (startVerse: começa nessa estrofe, letra visível) ou só atualiza os dados dele.
void PresentationHub::loadHymn(const QString &presentation, int hymnId, std::optional<int> startVerse)
{
    m_source->fetch(hymnId, this, [this, presentation, startVerse](std::optional<Hymn> hymn) {
        if (!hymn || !m_presentations.contains(presentation))
            return;
        m_known.remember(*hymn);
        Presentation &show = m_presentations[presentation];
        if (startVerse) {
            show.startHymnAt(*hymn, *startVerse);
        } else {
            show.updateHymn(*hymn);
        }
        commit(presentation);
    });
}

// Cada apresentação vem do primeiro input dela (na ordem da grade) que tem estado salvo.
void PresentationHub::adoptPresentations(const QList<plugin::InputRef> &refs)
{
    QHash<QString, Presentation> adopted;
    for (const plugin::InputRef &ref : refs) {
        const InputBinding &binding = m_bindings[ref.id];
        if (adopted.contains(binding.presentation))
            continue;
        if (binding.show.isEmpty() && !m_presentations.contains(binding.presentation))
            continue;
        adopted.insert(binding.presentation, binding.show.isEmpty() ? m_presentations.value(binding.presentation)
                                                                    : Presentation::fromMap(binding.show));
    }
    for (const plugin::InputRef &ref : refs) {
        if (!adopted.contains(m_bindings.value(ref.id).presentation))
            adopted.insert(m_bindings.value(ref.id).presentation, Presentation());
    }
    m_presentations = adopted;
    for (auto it = m_presentations.cbegin(); it != m_presentations.cend(); ++it) {
        const int hymnId = it.value().hymn().id;
        if (hymnId > 0)
            loadHymn(it.key(), hymnId, std::nullopt);
    }
}

void PresentationHub::applyFirstHymns(const QList<plugin::InputRef> &refs)
{
    for (const plugin::InputRef &ref : refs) {
        InputBinding &binding = m_bindings[ref.id];
        if (binding.firstHymn <= 0)
            continue;
        const int hymnId = std::exchange(binding.firstHymn, 0);
        const int verse = std::exchange(binding.firstVerse, 0); // inválida: primeira tela
        m_presentations[binding.presentation].enqueue(hymnId);
        loadHymn(binding.presentation, hymnId, verse);
    }
}

// Guarda o estado em todos os inputs da apresentação e redesenha os quadros deles.
void PresentationHub::commit(const QString &presentation)
{
    const Presentation show = m_presentations.value(presentation);
    m_events.observe(presentation, show);
    for (InputId input : std::as_const(m_order)) {
        const InputBinding &binding = m_bindings[input];
        if (binding.presentation != presentation)
            continue;
        m_host->setInputState(input, binding.toState(show));
        redraw(input);
    }
    publishState();
    ++m_revision;
    emit changed();
}

void PresentationHub::publishState()
{
    const QString main = mainPresentation();
    const auto show = m_presentations.constFind(main);
    if (main.isEmpty() || show == m_presentations.cend()) {
        m_host->publishState(HymnalState::Key, {});
        return;
    }
    m_host->publishState(HymnalState::Key, HymnalState::of({main, firstInputOf(main), &*show}, m_known));
}

InputId PresentationHub::firstInputOf(const QString &presentation) const
{
    const auto input = std::find_if(m_order.cbegin(), m_order.cend(), [&](InputId each) {
        return m_bindings.value(each).presentation == presentation;
    });
    return input == m_order.cend() ? NoInput : *input;
}

HymnFrame PresentationHub::frameFor(const Presentation &show, const InputBinding &binding) const
{
    HymnFrame frame = HymnFrame::of(show, settingFor(binding.settingId));
    frame.options.transparentBackground = binding.transparentBackground;
    return frame;
}

void PresentationHub::redraw(InputId input)
{
    const InputBinding binding = m_bindings.value(input);
    const HymnFrame frame = frameFor(m_presentations.value(binding.presentation), binding);
    m_output.show(input, frame.setting, frame.slide, frame.options);
    m_host->setInputStatus(input, statusOf(input));
    publishPosition(input);
}

// A tela atual vai para a barra sob o preview e o program (‹ 3 / 17 ›); sem hino, a barra some.
void PresentationHub::publishPosition(InputId input)
{
    const Presentation show = m_presentations.value(m_bindings.value(input).presentation);
    const int lines = linesFor(input);
    const bool hasHymn = show.hymn().id > 0;
    m_host->setInputPosition(input, show.slideIndex(lines), hasHymn ? show.slideCount(lines) : 0);
}

QString PresentationHub::statusOf(InputId input) const
{
    const Presentation show = m_presentations.value(m_bindings.value(input).presentation);
    if (show.hymn().id <= 0)
        return tr("Nenhum hino");
    const int lines = linesFor(input);
    const QString position = QStringLiteral("%1/%2").arg(show.slideIndex(lines) + 1).arg(show.slideCount(lines));
    return show.visible() ? tr("Hino %1 · %2").arg(show.hymn().number).arg(position)
                          : tr("Hino %1 · parado").arg(show.hymn().number);
}

QVariantList PresentationHub::slidesView(InputId input) const
{
    const Presentation show = m_presentations.value(m_bindings.value(input).presentation);
    const int lines = linesFor(input);
    const int currentIndex = show.slideIndex(lines);
    const QVariantList stanzas = HymnBrowser::stanzasOf(show.hymn());
    QVariantList result;
    const QList<Slide> slides = show.slides(lines);
    for (int index = 0; index < slides.size(); ++index) {
        const Slide &slide = slides.at(index);
        QString label = tr("Fim");
        for (const QVariant &stanza : stanzas) {
            if (stanza.toMap().value(QStringLiteral("verse")).toInt() == slide.verse && !slide.end)
                label = stanza.toMap().value(QStringLiteral("tag")).toString();
        }
        result.append(QVariantMap{{QStringLiteral("label"), label},
                                  {QStringLiteral("preview"), slide.text.section(QLatin1Char('\n'), 0, 0)},
                                  {QStringLiteral("verse"), slide.verse},
                                  {QStringLiteral("offset"), slide.offset},
                                  {QStringLiteral("chorus"), slide.chorus},
                                  {QStringLiteral("current"), index == currentIndex}});
    }
    return result;
}

} // namespace fourclip::meuhinario
