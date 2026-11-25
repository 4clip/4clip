#include "MultiviewController.h"

#include "InputModel.h"
#include "Logging.h"
#include "MultiviewModel.h"
#include "OutputSourceChoices.h"
#include "SwitcherController.h"

namespace fourclip {

namespace {

using Tally = MultiviewCell::Tally;

Tally tallyOf(const OutputSource &source, InputId program, InputId preview)
{
    if (source.kind == OutputSource::Kind::Program)
        return Tally::Program;
    if (source.kind == OutputSource::Kind::Preview)
        return Tally::Preview;
    if (source.kind != OutputSource::Kind::Input)
        return Tally::None;
    if (source.input == program)
        return Tally::Program;
    return source.input == preview ? Tally::Preview : Tally::None;
}

} // namespace

MultiviewController::MultiviewController(const InputModel *inputs, const SwitcherController *switcher,
                                         QObject *parent)
    : QObject(parent)
    , m_inputs(inputs)
    , m_switcher(switcher)
    , m_model(new MultiviewModel(this))
{
    Q_ASSERT(inputs && switcher);
    connect(switcher, &SwitcherController::programIdChanged, this, &MultiviewController::refresh);
    connect(switcher, &SwitcherController::previewIdChanged, this, &MultiviewController::refresh);
    // Qualquer mudança na lista de inputs muda nomes, números e as fontes disponíveis.
    const auto inputsChanged = [this] {
        refresh();
        emit sourcesChanged();
    };
    const auto inputsGone = [this, inputsChanged] {
        dropMissingInputs();
        inputsChanged();
    };
    connect(inputs, &InputModel::rowsInserted, this, inputsChanged);
    connect(inputs, &InputModel::rowsRemoved, this, inputsGone);
    connect(inputs, &InputModel::rowsMoved, this, inputsChanged);
    connect(inputs, &InputModel::dataChanged, this,
            [this, inputsChanged](const QModelIndex &, const QModelIndex &, const QList<int> &roles) {
                if (OutputSourceChoices::affectsChoices(roles))
                    inputsChanged();
                else if (roles.contains(InputModel::MutedRole) || roles.contains(InputModel::KindRole))
                    refresh(); // medidor do quadro: esmaece no mudo, some num tipo sem som
            });
    connect(inputs, &InputModel::modelReset, this, inputsGone);
    refresh();
}

void MultiviewController::reset(const MultiviewSettings &settings)
{
    const bool layoutDiffers = settings.layout != m_settings.layout;
    const bool optionsDiffer = settings.clock != m_settings.clock || settings.tally != m_settings.tally
                               || settings.names != m_settings.names || settings.meters != m_settings.meters;
    m_settings = settings;
    dropMissingInputs();
    refresh();
    if (layoutDiffers)
        emit layoutChanged();
    if (optionsDiffer)
        emit optionsChanged();
}

QVariantList MultiviewController::sources() const
{
    return OutputSourceChoices::build(*m_inputs, OutputSourceChoices::Multiview::Exclude);
}

void MultiviewController::setLayout(const QString &key)
{
    MultiviewSettings::Layout layout{};
    if (!MultiviewSettings::layoutFromKey(key, &layout) || layout == m_settings.layout)
        return;
    m_settings.layout = layout;
    qCInfo(lcOutput) << "Multiview:" << key;
    refresh();
    emit layoutChanged();
}

// Grava a lista inteira do layout: os quadros que vinham do padrão passam a ser escolha.
void MultiviewController::setCellSource(int index, const QString &key)
{
    bool ok = false;
    const OutputSource source = OutputSource::fromKey(key, &ok);
    const auto layout = m_settings.layout;
    const bool validIndex = index >= 0 && index < MultiviewSettings::cellCount(layout);
    if (!ok || !validIndex || source.kind == OutputSource::Kind::Multiview)
        return;
    if (source.kind == OutputSource::Kind::Input && !m_inputs->contains(source.input))
        return;
    QList<OutputSource> cells = m_settings.cellsOf(layout, inputIds());
    if (cells.at(index) == source)
        return;
    cells[index] = source;
    m_settings.cells[int(layout)] = cells;
    refresh();
}

void MultiviewController::setOption(const QString &option, bool on)
{
    bool *field = option == QLatin1String("clock")    ? &m_settings.clock
                  : option == QLatin1String("tally")  ? &m_settings.tally
                  : option == QLatin1String("names")  ? &m_settings.names
                  : option == QLatin1String("meters") ? &m_settings.meters
                                                      : nullptr;
    if (!field || *field == on)
        return;
    *field = on;
    refresh();
    emit optionsChanged();
}

void MultiviewController::restoreDefaults()
{
    reset(MultiviewSettings{});
}

QList<InputId> MultiviewController::inputIds() const
{
    QList<InputId> ids;
    for (const Input &input : m_inputs->inputs())
        ids.append(input.id);
    return ids;
}

// Input apagado (ou que o preset cita e não abriu) vira quadro vazio de vez: o InputModel
// reaproveita ids, e outro input com o mesmo id não pode aparecer num quadro sem ser escolhido.
void MultiviewController::dropMissingInputs()
{
    for (QList<OutputSource> &cells : m_settings.cells) {
        for (OutputSource &cell : cells) {
            if (cell.kind == OutputSource::Kind::Input && !m_inputs->contains(cell.input))
                cell = OutputSource::none();
        }
    }
}

void MultiviewController::refresh()
{
    const QList<OutputSource> sources = m_settings.cellsOf(m_settings.layout, inputIds());
    QList<MultiviewCell> cells;
    QStringList keys;
    for (int i = 0; i < sources.size(); ++i) {
        cells.append(cellFor(sources.at(i), i));
        keys.append(cells.last().source.key());
    }
    m_model->setCells(cells);
    if (keys != m_cellSources) {
        m_cellSources = keys;
        emit cellSourcesChanged();
    }
}

// Quadro de input que não existe sai vazio (vale também para o padrão do layout).
MultiviewCell MultiviewController::cellFor(const OutputSource &source, int index) const
{
    MultiviewCell cell;
    cell.rect = MultiviewSettings::cellRect(m_settings.layout, index);
    const Input *input = source.kind == OutputSource::Kind::Input ? m_inputs->find(source.input) : nullptr;
    cell.source = source.kind == OutputSource::Kind::Input && !input ? OutputSource::none() : source;
    if (input) {
        cell.inputNumber = m_inputs->rowOf(input->id) + 1;
        cell.name = input->name;
    }
    if (m_settings.tally && m_switcher)
        cell.tally = tallyOf(cell.source, m_switcher->programId(), m_switcher->previewId());
    applyMeter(cell, input);
    return cell;
}

// Medidor: Program sempre (o som que sai); Input e Preview pelo tipo do input (InputKind::hasAudio).
// O mudo do input não tira o medidor, só esmaece.
void MultiviewController::applyMeter(MultiviewCell &cell, const Input *input) const
{
    if (cell.source.kind == OutputSource::Kind::Preview && m_switcher)
        input = m_inputs->find(m_switcher->previewId());
    const bool sounds = cell.source.kind == OutputSource::Kind::Program || (input && InputKind::hasAudio(input->kind));
    cell.meter = m_settings.meters && sounds;
    cell.muted = cell.source.kind != OutputSource::Kind::Program && input && input->muted;
}

} // namespace fourclip
