#include "NdiBufferSlots.h"

namespace fourclip {

NdiBufferSlots::NdiBufferSlots(int count)
    : m_states(std::size_t(count), State::Free)
    , m_order(std::size_t(count), 0)
{
}

int NdiBufferSlots::reserve()
{
    for (int slot = 0; slot < count(); ++slot) {
        if (m_states[std::size_t(slot)] == State::Free) {
            m_states[std::size_t(slot)] = State::Filling;
            return slot;
        }
    }
    return None;
}

void NdiBufferSlots::publish(int slot)
{
    m_states[std::size_t(slot)] = State::Ready;
    m_order[std::size_t(slot)] = m_next++;
}

int NdiBufferSlots::takeOldest()
{
    int oldest = None;
    for (int slot = 0; slot < count(); ++slot) {
        if (m_states[std::size_t(slot)] != State::Ready)
            continue;
        if (oldest == None || m_order[std::size_t(slot)] < m_order[std::size_t(oldest)])
            oldest = slot;
    }
    if (oldest != None)
        m_states[std::size_t(oldest)] = State::Sending;
    return oldest;
}

void NdiBufferSlots::release(int slot)
{
    m_states[std::size_t(slot)] = State::Free;
}

bool NdiBufferSlots::hasReady() const
{
    for (State state : m_states) {
        if (state == State::Ready)
            return true;
    }
    return false;
}

bool NdiBufferSlots::anyInUse() const
{
    for (State state : m_states) {
        if (state == State::Filling || state == State::Sending)
            return true;
    }
    return false;
}

void NdiBufferSlots::dropReady()
{
    for (State &state : m_states) {
        if (state == State::Ready)
            state = State::Free;
    }
}

} // namespace fourclip
