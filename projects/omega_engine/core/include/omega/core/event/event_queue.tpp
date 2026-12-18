#ifndef OMEGA_EVENT_QUEUE_TPP
#define OMEGA_EVENT_QUEUE_TPP

#include <algorithm>

namespace omega
{

template <typename TEvent> void EventQueue<TEvent>::swap_buffers()
{
    m_buffer_processing.clear();
    std::swap(m_buffer_incoming, m_buffer_processing);
}

template <typename TEvent> void EventQueue<TEvent>::push(TEvent&& event)
{
    m_buffer_incoming.push_back(std::forward<TEvent>(event));
}

template <typename TEvent> void EventQueue<TEvent>::push_current(TEvent&& event)
{
    m_buffer_processing.push_back(std::forward<TEvent>(event));
}

template <typename TEvent> const std::vector<TEvent>& EventQueue<TEvent>::get_events() const
{
    return m_buffer_processing;
}

} // namespace omega

#endif // OMEGA_EVENT_QUEUE_TPP
