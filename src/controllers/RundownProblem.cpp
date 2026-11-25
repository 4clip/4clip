#include "RundownProblem.h"

namespace fourclip {

bool RundownProblem::show(const QString &label, const QString &inputName)
{
    const Refused refused{label, inputName};
    if (m_refused == refused)
        return false;
    m_refused = refused;
    return true;
}

bool RundownProblem::clear()
{
    if (!m_refused)
        return false;
    m_refused.reset();
    return true;
}

QString RundownProblem::text() const
{
    if (!m_refused)
        return {};
    return tr("Não deu para preparar “%1” no input %2. Confira se o plugin está ativo e se o conteúdo "
              "está neste computador.")
        .arg(m_refused->label, m_refused->inputName);
}

} // namespace fourclip
