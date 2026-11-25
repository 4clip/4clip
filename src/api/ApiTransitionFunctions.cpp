#include "ApiTransitionFunctions.h"

#include "TransitionsController.h"

#include <utility>

namespace fourclip {

namespace {

const QString ValueKey = QStringLiteral("value");

} // namespace

ApiTransitionFunctions::ApiTransitionFunctions(TransitionsController *transitions, RunNamed run)
    : m_transitions(transitions)
    , m_run(std::move(run))
{
    Q_ASSERT(m_transitions && m_run);
}

void ApiTransitionFunctions::addTo(const Register &add)
{
    for (int index = 0; index < TransitionButtonCount; ++index) {
        const QString number = QString::number(index + 1);
        add(QStringLiteral("Transition") + number, [this, index](const ApiParams &p) { return runButton(index, p); });
        add(QStringLiteral("Stinger") + number, [this, index](const ApiParams &p) { return runStinger(index + 1, p); });
        add(QStringLiteral("SetTransitionEffect") + number,
            [this, index](const ApiParams &p) { return setEffect(index, p); });
        add(QStringLiteral("SetTransitionDuration") + number,
            [this, index](const ApiParams &p) { return setDuration(index, p); });
    }
}

ApiResult ApiTransitionFunctions::runButton(int index, const ApiParams &params) const
{
    return m_run(params, m_transitions->nameAt(index));
}

// Stinger2 = o segundo botão do tipo Stinger, onde quer que ele esteja no painel.
ApiResult ApiTransitionFunctions::runStinger(int ordinal, const ApiParams &params) const
{
    const auto index = TransitionButtonList::indexOfKind(m_transitions->buttons(), TransitionKind::Stinger, ordinal);
    if (!index)
        return ApiResult::failure(tr("Não há um Stinger %1 nos botões de transição.").arg(ordinal));
    return runButton(*index, params);
}

ApiResult ApiTransitionFunctions::setEffect(int index, const ApiParams &params) const
{
    const QString value = params.value(ValueKey).trimmed();
    const auto kind = Transitions::kindFromName(value);
    if (!kind)
        return ApiResult::failure(tr("Efeito de transição desconhecido: %1. Use um destes: %2.")
                                      .arg(value, Transitions::kindNames().join(QStringLiteral(", "))));
    m_transitions->setKind(index, Transitions::kindName(*kind));
    return ApiResult::success();
}

// A duração é ajustada aos limites do botão (TransitionSpec::MinDurationMs..MaxDurationMs).
ApiResult ApiTransitionFunctions::setDuration(int index, const ApiParams &params) const
{
    bool ok = false;
    const int durationMs = params.value(ValueKey).trimmed().toInt(&ok);
    if (!ok)
        return ApiResult::failure(tr("O parâmetro value precisa ser a duração em milissegundos."));
    if (m_transitions->button(index).kind == TransitionKind::Cut)
        return ApiResult::failure(tr("O botão de transição %1 é Cut, que não tem duração.").arg(index + 1));
    m_transitions->setDuration(index, durationMs);
    return ApiResult::success();
}

} // namespace fourclip
