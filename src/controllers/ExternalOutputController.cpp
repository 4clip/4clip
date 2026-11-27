#include "ExternalOutputController.h"

#include "EngineOutputSync.h"
#include "ExternalOutputModel.h"
#include "InputModel.h"
#include "Logging.h"
#include "OutputSourceChoices.h"
#include "ProgramScreenOutput.h"
#include "ScreenList.h"
#include "TrainingMode.h"

#include <QScopedValueRollback>

#include <algorithm>

namespace fourclip {

namespace {

using Status = ExternalOutputRow::Status;
using Placed = OutputPlacement::State;

Status engineStatus(EngineOutputSync::State state)
{
    switch (state) {
    case EngineOutputSync::State::Live: return Status::Live;
    case EngineOutputSync::State::Failed: return Status::Failed;
    default: return Status::Starting;
    }
}

Status statusOf(const OutputPlacement &placement, EngineOutputSync::State engine)
{
    switch (placement.state) {
    case Placed::Fullscreen: return Status::Fullscreen;
    case Placed::Windowed: return placement.noSecondScreen ? Status::NoSecondScreen : Status::Windowed;
    case Placed::Engine: return engineStatus(engine);
    case Placed::Disconnected: return Status::Disconnected;
    case Placed::ScreenInUse: return Status::ScreenInUse;
    case Placed::Unavailable: return Status::Unavailable;
    default: return Status::Off;
    }
}

bool isConnected(const QList<ScreenInfo> &screens, const QString &id)
{
    return std::any_of(screens.cbegin(), screens.cend(), [&id](const ScreenInfo &screen) { return screen.id == id; });
}

// `reason`: por que está indisponível (EngineOutputSync::unavailableReason); "" se disponível.
QVariantMap destinationChoice(const OutputDestination &destination, bool available, const QString &reason)
{
    return {{QStringLiteral("id"), destination.key()},
            {QStringLiteral("kind"), destination.key()},
            {QStringLiteral("available"), available},
            {QStringLiteral("reason"), reason}};
}

QVariantMap screenChoice(const ScreenInfo &screen, int number, bool connected)
{
    return {{QStringLiteral("id"), OutputDestination{OutputDestination::Kind::Screen, screen.id}.key()},
            {QStringLiteral("kind"), QStringLiteral("screen")},
            {QStringLiteral("number"), number},
            {QStringLiteral("name"), screen.name},
            {QStringLiteral("primary"), screen.primary},
            {QStringLiteral("connected"), connected},
            {QStringLiteral("available"), connected},
            {QStringLiteral("reason"), QString()}};
}

} // namespace

ExternalOutputController::ExternalOutputController(Engine *engine, ScreenList *screens, const InputModel *inputs,
                                                   const QString &ndiMachine, QObject *parent)
    : QObject(parent)
    , m_screens(screens)
    , m_inputs(inputs)
    , m_engineOutputs(new EngineOutputSync(engine, ndiMachine, this))
    , m_model(new ExternalOutputModel(this))
{
    Q_ASSERT(screens && inputs);
    connect(screens, &ScreenList::changed, this, &ExternalOutputController::refresh);
    connect(m_engineOutputs, &EngineOutputSync::stateChanged, this, &ExternalOutputController::refresh);
    connect(inputs, &InputModel::rowsInserted, this, &ExternalOutputController::sourcesChanged);
    connect(inputs, &InputModel::rowsRemoved, this, &ExternalOutputController::sourcesChanged);
    connect(inputs, &InputModel::rowsMoved, this, &ExternalOutputController::sourcesChanged);
    connect(inputs, &InputModel::dataChanged, this,
            [this](const QModelIndex &, const QModelIndex &, const QList<int> &roles) {
                if (OutputSourceChoices::affectsChoices(roles))
                    emit sourcesChanged();
            });
    connect(inputs, &InputModel::modelReset, this, &ExternalOutputController::sourcesChanged);
    connect(inputs, &InputModel::rowsRemoved, this, &ExternalOutputController::dropRemovedInputs);
    connect(inputs, &InputModel::modelReset, this, &ExternalOutputController::dropRemovedInputs);
    refresh();
}

// O preset pode citar um input que não abriu (tipo desconhecido, JSON editado à mão).
void ExternalOutputController::reset(const ExternalOutputs &outputs)
{
    m_outputs = outputs;
    dropMissingInputs();
    refresh();
}

QVariantList ExternalOutputController::sources() const
{
    return OutputSourceChoices::build(*m_inputs, OutputSourceChoices::Multiview::Include);
}

QVariantList ExternalOutputController::destinations() const
{
    using Kind = OutputDestination::Kind;
    QVariantList list{destinationChoice({Kind::AutoScreen, {}}, true, {})};
    const QList<ScreenInfo> screens = m_screens ? m_screens->screens() : QList<ScreenInfo>{};
    for (int i = 0; i < screens.size(); ++i)
        list.append(screenChoice(screens.at(i), i + 1, true));
    list.append(missingScreens());
    list.append(destinationChoice({Kind::Window, {}}, true, {}));
    for (Kind kind : {Kind::Ndi, Kind::Sdi, Kind::VirtualCamera})
        list.append(destinationChoice({kind, {}}, m_engineOutputs->supports(kind),
                                      m_engineOutputs->unavailableReason(kind)));
    return list;
}

// Monitores escolhidos que não estão ligados continuam na lista, para a escolha aparecer.
QVariantList ExternalOutputController::missingScreens() const
{
    const QList<ScreenInfo> screens = m_screens ? m_screens->screens() : QList<ScreenInfo>{};
    QVariantList missing;
    QStringList seen;
    for (const ExternalOutput &output : m_outputs) {
        const QString &id = output.destination.screen;
        if (output.destination.kind != OutputDestination::Kind::Screen || isConnected(screens, id) || seen.contains(id))
            continue;
        seen.append(id);
        missing.append(screenChoice({id, id.section(QLatin1Char('#'), 0, 0)}, 0, false));
    }
    return missing;
}

// Só destinos que existem agora: monitor ligado, recurso que o motor tem.
bool ExternalOutputController::canChoose(const OutputDestination &destination) const
{
    if (destination.kind == OutputDestination::Kind::Screen)
        return m_screens && isConnected(m_screens->screens(), destination.screen);
    return destination.usesWindow() || m_engineOutputs->supports(destination.kind);
}

bool ExternalOutputController::screenOutputActive() const
{
    return ProgramScreenOutput::isOn(m_outputs);
}

void ExternalOutputController::setScreenOutputActive(bool on)
{
    if (on && refusedInTraining())
        return;
    const ExternalOutputs next = ProgramScreenOutput::switched(m_outputs, on);
    if (next == m_outputs)
        return;
    m_outputs = next;
    qCInfo(lcOutput) << "Tela cheia do rodapé" << (on ? "ligada" : "desligada");
    refresh();
}

const ExternalOutputRow *ExternalOutputController::screenOutputRow() const
{
    const int index = ProgramScreenOutput::find(m_outputs);
    return index >= 0 && index < m_model->rows().size() ? &m_model->rows().at(index) : nullptr;
}

bool ExternalOutputController::screenOutputShowing() const
{
    const ExternalOutputRow *row = screenOutputRow();
    return row && row->showsWindow();
}

QString ExternalOutputController::screenOutputStatus() const
{
    const ExternalOutputRow *row = screenOutputRow();
    return ExternalOutputModel::statusKey(row ? row->status : Status::Off);
}

QString ExternalOutputController::screenOutputDestination() const
{
    const int index = ProgramScreenOutput::find(m_outputs);
    return index >= 0 ? m_outputs[index].destination.key() : QString();
}

void ExternalOutputController::showScreenOutputOn(const QString &destinationKey)
{
    bool ok = false;
    const OutputDestination destination = OutputDestination::fromKey(destinationKey, &ok);
    if (!ok || !destination.usesWindow() || !canChoose(destination) || refusedInTraining())
        return;
    const ExternalOutputs next = ProgramScreenOutput::aimedAt(m_outputs, destination);
    if (next == m_outputs)
        return;
    m_outputs = next;
    qCInfo(lcOutput) << "Tela cheia do rodapé em" << destination.key();
    refresh();
}

int ExternalOutputController::screenOutputScreen() const
{
    const ExternalOutputRow *row = screenOutputRow();
    return row && row->showsWindow() ? row->screenIndex + 1 : 0;
}

void ExternalOutputController::setSource(int index, const QString &key)
{
    bool ok = false;
    const OutputSource source = OutputSource::fromKey(key, &ok);
    if (index < 0 || index >= ExternalOutputCount || !ok)
        return;
    if (source.kind == OutputSource::Kind::Input && !m_inputs->contains(source.input))
        return;
    ExternalOutput output = m_outputs[index];
    output.source = source;
    update(index, output);
}

void ExternalOutputController::setDestination(int index, const QString &key)
{
    bool ok = false;
    const OutputDestination destination = OutputDestination::fromKey(key, &ok);
    if (index < 0 || index >= ExternalOutputCount || !ok)
        return;
    if (!canChoose(destination))
        return;
    ExternalOutput output = m_outputs[index];
    output.destination = destination;
    update(index, output);
}

void ExternalOutputController::setActive(int index, bool on)
{
    if (index < 0 || index >= ExternalOutputCount || (on && refusedInTraining()))
        return;
    ExternalOutput output = m_outputs[index];
    output.active = on;
    update(index, output);
}

bool ExternalOutputController::refusedInTraining()
{
    return refusedByTraining(m_training);
}

void ExternalOutputController::restoreDefaults()
{
    m_outputs = OutputSettings::defaultOutputs();
    refresh();
}

void ExternalOutputController::update(int index, const ExternalOutput &output)
{
    if (m_outputs[index] == output)
        return;
    m_outputs[index] = output;
    qCInfo(lcOutput) << "Saída externa" << index + 1 << output.source.key() << "->" << output.destination.key()
                     << (output.active ? "ligada" : "desligada");
    refresh();
}

// Input apagado: a saída que o mostrava fica preta (não troca sozinha para outra imagem; no
// NDI e na câmera virtual, para de enviar).
void ExternalOutputController::dropRemovedInputs()
{
    if (dropMissingInputs())
        refresh();
}

bool ExternalOutputController::dropMissingInputs()
{
    bool changed = false;
    for (ExternalOutput &output : m_outputs) {
        if (output.source.kind == OutputSource::Kind::Input && !m_inputs->contains(output.source.input)) {
            output.source = OutputSource::none();
            changed = true;
        }
    }
    return changed;
}

void ExternalOutputController::refresh()
{
    // O motor pode confirmar dentro do próprio pedido; as linhas saem uma vez, no fim.
    if (m_refreshing)
        return;
    QScopedValueRollback guard(m_refreshing, true);
    const QList<ScreenInfo> screens = m_screens ? m_screens->screens() : QList<ScreenInfo>{};
    const OutputPlacements placements = OutputRouting::place(
        m_outputs, screens, [this](OutputDestination::Kind kind) { return m_engineOutputs->supports(kind); });
    EngineOutputSync::Requests requests;
    for (int i = 0; i < ExternalOutputCount; ++i) {
        if (placements[i].state == Placed::Engine)
            requests[i] = EngineOutputSync::requestFor(m_outputs[i], i);
    }
    m_engineOutputs->apply(requests);
    m_model->setRows(buildRows(placements, screens));
    notifyLists();
}

void ExternalOutputController::notifyLists()
{
    const QVariantList destinationList = destinations();
    if (destinationList != m_destinations) {
        m_destinations = destinationList;
        emit destinationsChanged();
    }
    if (screenOutputStatus() != m_screenOutputStatus || screenOutputScreen() != m_screenOutputScreen
        || screenOutputDestination() != m_screenOutputDestination) {
        m_screenOutputStatus = screenOutputStatus();
        m_screenOutputScreen = screenOutputScreen();
        m_screenOutputDestination = screenOutputDestination();
        emit screenOutputStateChanged();
    }
    if (screenOutputActive() != m_screenOutputActive) {
        m_screenOutputActive = screenOutputActive();
        emit screenOutputActiveChanged();
    }
}

QList<ExternalOutputRow> ExternalOutputController::buildRows(const OutputPlacements &placements,
                                                             const QList<ScreenInfo> &screens) const
{
    QList<ExternalOutputRow> rows;
    for (int i = 0; i < ExternalOutputCount; ++i) {
        ExternalOutputRow row;
        row.output = m_outputs[i];
        row.status = statusOf(placements[i], m_engineOutputs->state(i));
        row.screenIndex = placements[i].screen;
        if (row.screenIndex >= 0 && row.screenIndex < screens.size())
            row.screen = screens.at(row.screenIndex);
        row.conflictWith = placements[i].conflictWith;
        row.networkName = m_engineOutputs->displayName(m_outputs[i], i);
        if (row.status == Status::Unavailable)
            row.reasonKey = m_engineOutputs->unavailableReason(m_outputs[i].destination.kind);
        rows.append(row);
    }
    return rows;
}

void ExternalOutputController::setTrainingMode(TrainingMode *training)
{
    m_training = training;
}

} // namespace fourclip
