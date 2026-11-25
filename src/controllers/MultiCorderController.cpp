#include "MultiCorderController.h"

#include "InputModel.h"
#include "Logging.h"
#include "OutputController.h"
#include "RecordingController.h"
#include "TrainingMode.h"

#include <algorithm>
#include <utility>

namespace fourclip {

namespace {

constexpr int TickMs = 1000;

RecordingSettings::FileNaming isoNaming(const QString &preset, const Input &input, IsoContent content)
{
    if (content == IsoContent::AudioOnly)
        return RecordingSettings::FileNaming::isoAudio(preset, input.name);
    return RecordingSettings::FileNaming::iso(preset, input.name);
}

} // namespace

MultiCorderController::MultiCorderController(Parts parts, QObject *parent)
    : QObject(parent)
    , m_engine(parts.engine)
    , m_inputs(parts.inputs)
    , m_recording(parts.recording)
    , m_output(parts.output)
{
    Q_ASSERT(parts.engine && parts.inputs && parts.recording && parts.output);
    // O estado mostrado é o que o motor confirma, não o que foi pedido.
    connect(parts.engine, &Engine::isoRecordingStateChanged, this, &MultiCorderController::applyState);
    connect(parts.engine, &Engine::isoRecordingFailed, this, &MultiCorderController::reportFailure);
    connect(m_output, &OutputController::recordingChanged, this, &MultiCorderController::followRecording);
    connect(m_recording, &RecordingController::changed, this, &MultiCorderController::recordingSettingsChanged);
    m_marks = m_recording->settings().multiCorder.isoInputs;
    m_isoRate = m_recording->isoGigabytesPerInput();
    watchInputs();
    pushAudioOnly();
    m_clock.setInterval(TickMs);
    connect(&m_clock, &QTimer::timeout, this, &MultiCorderController::tick);
}

void MultiCorderController::watchInputs()
{
    // Input apagado sai da lista (o id pode ser reaproveitado por outro input).
    connect(m_inputs, &QAbstractItemModel::rowsRemoved, this, &MultiCorderController::inputsRemoved);
    connect(m_inputs, &QAbstractItemModel::modelReset, this, &MultiCorderController::inputsReplaced);
    connect(m_inputs, &QAbstractItemModel::rowsInserted, this, [this] {
        pushAudioOnly();
        emit inputsChanged();
    });
    connect(m_inputs, &QAbstractItemModel::rowsMoved, this, &MultiCorderController::inputsChanged);
    connect(m_inputs, &QAbstractItemModel::dataChanged, this,
            [this](const QModelIndex &, const QModelIndex &, const QList<int> &roles) { inputsEdited(roles); });
}

// Nome e detalhe aparecem na lista; o arquivo (SettingsRole) decide se o input é só de áudio
// (grava WAV). A marca continua: só muda o arquivo e a estimativa.
void MultiCorderController::inputsEdited(const QList<int> &roles)
{
    static const QList<int> shown{InputModel::NameRole, InputModel::DetailRole, InputModel::SettingsRole};
    const bool all = roles.isEmpty();
    if (!all && std::none_of(roles.cbegin(), roles.cend(), [](int role) { return shown.contains(role); }))
        return;
    if (all || roles.contains(InputModel::SettingsRole))
        pushAudioOnly();
    emit inputsChanged();
}

// As estimativas de disco do RecordingController contam o WAV dos inputs só de áudio.
void MultiCorderController::pushAudioOnly()
{
    m_recording->setAudioOnlyInputs(MultiCorderSettings::audioOnlyIds(m_inputs->inputs()));
}

QString MultiCorderController::time() const
{
    return OutputController::formatElapsed(m_seconds);
}

QVariantList MultiCorderController::inputs() const
{
    const QList<InputId> marked = markedInputs();
    QVariantList list;
    const QList<Input> &all = m_inputs->inputs();
    for (int row = 0; row < all.size(); ++row) {
        const Input &input = all.at(row);
        const bool audioOnly = MultiCorderSettings::contentOf(input) == IsoContent::AudioOnly;
        list.append(QVariantMap{
            {QStringLiteral("id"), input.id},
            {QStringLiteral("number"), row + 1},
            {QStringLiteral("name"), input.name},
            {QStringLiteral("detail"), input.detail},
            {QStringLiteral("marked"), marked.contains(input.id)},
            {QStringLiteral("audioOnly"), audioOnly},
            {QStringLiteral("gigabytesPerHour"), audioOnly ? RecordingSettings::wavGigabytesPerHour() : m_isoRate},
        });
    }
    return list;
}

QList<InputId> MultiCorderController::markedInputs() const
{
    QList<InputId> marked = m_recording->settings().multiCorder.isoInputs;
    marked.removeIf([this](InputId id) { return !m_inputs->contains(id); });
    return marked;
}

// O preset (RecordingController::reset), as marcas e a qualidade (GB/h de cada linha) mudam por
// lá; o resto da gravação (pasta, disco, nome) não muda a lista.
void MultiCorderController::recordingSettingsChanged()
{
    if (pruneMarks())
        return; // setMultiCorder volta aqui com as marcas já limpas
    const QList<InputId> marks = m_recording->settings().multiCorder.isoInputs;
    const double isoRate = m_recording->isoGigabytesPerInput();
    if (marks == m_marks && isoRate == m_isoRate)
        return;
    m_marks = marks;
    m_isoRate = isoRate;
    emit inputsChanged();
}

// Tira das marcas os inputs apagados. true se mudou alguma.
bool MultiCorderController::pruneMarks()
{
    MultiCorderSettings settings = m_recording->settings().multiCorder;
    settings.keepOnly(m_inputs->inputs());
    if (settings == m_recording->settings().multiCorder)
        return false;
    m_recording->setMultiCorder(settings);
    return true;
}

void MultiCorderController::toggle()
{
    if (m_active)
        stop();
    else
        start();
}

void MultiCorderController::start()
{
    m_startedWithRecording = false; // ligado à mão: parar o REC não desliga
    begin();
}

void MultiCorderController::begin()
{
    if (m_active)
        return;
    if (refusedByTraining(m_training))
        return;
    const QList<InputId> marked = markedInputs();
    if (marked.isEmpty()) {
        emit failed(tr("Nenhum input marcado para o MultiCorder. Marque os inputs em Configurações › Gravação."));
        return;
    }
    QString error;
    const QList<IsoTarget> files = targets(marked, &error);
    if (files.isEmpty()) {
        emit failed(error);
        return;
    }
    qCInfo(lcOutput) << "MultiCorder:" << files.size() << "inputs";
    m_names.clear();
    for (InputId id : marked)
        m_names.insert(id, m_inputs->find(id)->name);
    m_files.clear();
    for (const IsoTarget &file : files)
        m_files.append(file.path);
    const OutputEncoding encoding = m_recording->isoEncoding();
    m_audioMix = encoding.audioMix;
    m_engine->startIsoRecording(files, encoding);
}

// Dois inputs com o mesmo nome (ou iguais depois da limpeza: "Câmera 1/2" e "Câmera 1 2") não
// dividem o arquivo: os caminhos desta partida contam como ocupados. Input só de áudio grava WAV
// (a extensão já separa do MP4/MOV de um input de mesmo nome).
QList<IsoTarget> MultiCorderController::targets(const QList<InputId> &marked, QString *error) const
{
    QList<IsoTarget> files;
    QSet<QString> reserved;
    for (InputId id : marked) {
        const Input &input = *m_inputs->find(id);
        const IsoContent content = MultiCorderSettings::contentOf(input);
        const auto naming = isoNaming(m_recording->presetName(), input, content);
        const QString path = m_recording->filePath(naming, error, reserved);
        if (path.isEmpty())
            return {};
        reserved.insert(path);
        files.append(IsoTarget{id, path, content});
    }
    return files;
}

void MultiCorderController::stop()
{
    m_startedWithRecording = false;
    if (m_active)
        m_engine->stopIsoRecording();
}

void MultiCorderController::setMarked(int inputId, bool marked)
{
    if (!m_inputs->contains(inputId))
        return;
    MultiCorderSettings settings = m_recording->settings().multiCorder;
    if (settings.isoInputs.contains(inputId) == marked)
        return;
    if (marked)
        settings.isoInputs.append(inputId);
    else
        settings.isoInputs.removeAll(inputId);
    m_recording->setMultiCorder(settings);
}

// "Iniciar MultiCorder junto com a gravação": REC liga os ISOs e, ao parar, desliga os que
// ligou (um MultiCorder ligado à mão continua). Sem inputs marcados, REC grava só o program.
void MultiCorderController::followRecording()
{
    if (!m_output->recording()) {
        if (m_startedWithRecording)
            stop();
        return;
    }
    if (m_active || !m_recording->settings().multiCorder.isoWithRecording || markedInputs().isEmpty())
        return;
    m_startedWithRecording = true;
    begin();
}

void MultiCorderController::applyState(bool active)
{
    if (!active)
        m_startedWithRecording = false; // inclusive quando o motor recusou o início
    if (m_active == active)
        return;
    m_active = active;
    m_seconds = 0;
    if (active) {
        m_clock.start();
    } else {
        m_clock.stop();
    }
    emit activeChanged();
    emit timeChanged();
    if (!active && !m_files.isEmpty())
        emit recorded(std::exchange(m_files, {}));
}

// O nome é o do input quando o MultiCorder começou: apagado (ou com o id já reaproveitado por
// outro input), o aviso ainda fala do input certo.
void MultiCorderController::reportFailure(InputId input, const QString &reason)
{
    QString name = m_names.value(input);
    if (name.isEmpty())
        name = m_inputs->contains(input) ? m_inputs->find(input)->name : tr("um input");
    emit failed(tr("MultiCorder: %1 não está gravando (%2).").arg(name, reason));
}

void MultiCorderController::inputsRemoved()
{
    pushAudioOnly();
    if (!pruneMarks())
        emit inputsChanged(); // a linha sumiu da lista mesmo sem marca
}

// Outra lista inteira de inputs (abrir um preset): os ISOs gravam as cenas dos inputs, que
// vão ser trocadas, então o MultiCorder para. Ligar de novo começa arquivos novos.
void MultiCorderController::inputsReplaced()
{
    if (m_active) {
        qCInfo(lcOutput) << "MultiCorder parado: outra lista de inputs";
        stop();
    }
    inputsRemoved();
}

void MultiCorderController::tick()
{
    ++m_seconds;
    emit timeChanged();
}

void MultiCorderController::setTrainingMode(TrainingMode *training)
{
    m_training = training;
}

} // namespace fourclip
