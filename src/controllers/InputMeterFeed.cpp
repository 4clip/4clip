#include "InputMeterFeed.h"

#include "InputModel.h"
#include "Logging.h"

#include <algorithm>
#include <cmath>

namespace fourclip {

namespace {

// Meia unidade de dB é menos de meio pixel na barra do cartão e evita acordar a grade por ruído
// de fundo variando centésimos de dB a 20 Hz.
double roundMeterDb(double db)
{
    if (!std::isfinite(db) || db <= AudioVolume::MinDb)
        return AudioVolume::MinDb;
    return std::round(db * 2.0) / 2.0;
}

} // namespace

InputMeterFeed::InputMeterFeed(Engine *engine, const InputModel *inputs, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_inputs(inputs)
{
    Q_ASSERT(engine && inputs);
    connect(engine, &Engine::inputAudioLevels, this, &InputMeterFeed::onLevels);
    connect(inputs, &InputModel::rowsRemoved, this, &InputMeterFeed::forgetMissing);
    // Projeto novo: o InputModel reaproveita ids, então nenhum nível antigo vale.
    connect(inputs, &InputModel::modelReset, this, [this] {
        m_levels.clear();
        sendRequest();
    });
}

void InputMeterFeed::request(const QObject *consumer, const QList<InputId> &inputs)
{
    if (!consumer)
        return;
    if (!m_requests.contains(consumer)) {
        connect(consumer, &QObject::destroyed, this, [this, consumer] {
            m_requests.remove(consumer);
            sendRequest();
        });
    }
    m_requests.insert(consumer, inputs); // vazio fica como entrada vazia: a ligação acima é uma só
    sendRequest();
}

InputAudioLevel InputMeterFeed::level(InputId input) const
{
    InputAudioLevel silent;
    silent.input = input;
    return m_levels.value(input, silent);
}

void InputMeterFeed::onLevels(const QList<InputAudioLevel> &levels)
{
    bool stored = false;
    for (InputAudioLevel level : levels) {
        if (!m_sent.contains(level.input))
            continue;
        level.leftDb = roundMeterDb(level.leftDb);
        level.rightDb = roundMeterDb(level.rightDb);
        // O motor mede 20 vezes por segundo, inclusive o silêncio. Nível igual não acorda o QML:
        // cada aviso reavalia os medidores ativos da grade.
        const auto known = m_levels.constFind(level.input);
        if (known != m_levels.cend() && known.value() == level)
            continue;
        m_levels.insert(level.input, level);
        stored = true;
    }
    if (stored)
        emit levelsChanged();
}

void InputMeterFeed::forgetMissing()
{
    for (auto it = m_levels.begin(); it != m_levels.end();) {
        if (m_inputs && m_inputs->contains(it.key()))
            ++it;
        else
            it = m_levels.erase(it);
    }
    sendRequest();
}

void InputMeterFeed::sendRequest()
{
    const QList<InputId> inputs = wanted();
    if (inputs == m_sent)
        return;
    m_sent = inputs;
    for (auto it = m_levels.begin(); it != m_levels.end();) {
        if (m_sent.contains(it.key()))
            ++it;
        else
            it = m_levels.erase(it);
    }
    qCDebug(lcEngine) << "Medidores por input:" << m_sent;
    if (m_engine)
        m_engine->setMeteredInputs(m_sent);
}

QList<InputId> InputMeterFeed::wanted() const
{
    QList<InputId> inputs;
    for (const QList<InputId> &requested : m_requests) {
        for (InputId input : requested) {
            if (m_inputs && m_inputs->contains(input))
                inputs.append(input);
        }
    }
    std::sort(inputs.begin(), inputs.end());
    inputs.erase(std::unique(inputs.begin(), inputs.end()), inputs.end());
    return inputs;
}

} // namespace fourclip
