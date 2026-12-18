#ifndef OMEGA_EVENT_TPP
#define OMEGA_EVENT_TPP

#include <utility>

namespace omega
{

template <typename TEvent> void EventSystem::publish(TEvent event)
{
    get_queue<TEvent>().push(std::move(event));
}

template <typename TEvent> void EventSystem::publish_current(TEvent event)
{
    get_queue<TEvent>().push_current(std::move(event));
}

template <typename TEvent> EventQueue<TEvent>& EventSystem::get_queue()
{
    std::type_index type = typeid(TEvent);

    auto it = m_queues.find(type);
    if (it != m_queues.end())
        return *static_cast<EventQueue<TEvent>*>(it->second.get());

    auto queue = std::make_unique<EventQueue<TEvent>>();
    EventQueue<TEvent>& reference = *queue;

    m_queues.emplace(type, std::move(queue));

    return reference;
}

} // namespace omega

#endif // OMEGA_EVENT_TPP
