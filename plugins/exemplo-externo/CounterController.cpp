#include "CounterController.h"

namespace exemplo {

CounterController::CounterController(QObject *parent)
    : QObject(parent)
{
}

void CounterController::increment()
{
    setCount(m_count + 1);
}

void CounterController::reset()
{
    setCount(0);
}

void CounterController::setCount(int count)
{
    if (m_count == count)
        return;
    m_count = count;
    emit countChanged();
}

} // namespace exemplo
