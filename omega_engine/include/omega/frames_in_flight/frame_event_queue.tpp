#ifndef FRAME_EVENT_QUEUE_TPP
#define FRAME_EVENT_QUEUE_TPP

#include <omega/core/event/event_system.hpp>

namespace omega
{

template <typename TEvent>
FrameEventQueue<TEvent>::FrameEventQueue(uint32_t frames_in_flight) : m_frame_events(frames_in_flight)
{
}

template <typename TEvent> void FrameEventQueue<TEvent>::capture(EventSystem& event_system)
{
    auto& events = event_system.get_queue<TEvent>().get_events();
    for (auto& frame_events : m_frame_events)
    {
        frame_events.insert(frame_events.end(), events.begin(), events.end());
    }
}

template <typename TEvent> void FrameEventQueue<TEvent>::clear(uint32_t frame_index)
{
    m_frame_events[frame_index].clear();
}

template <typename TEvent> const std::vector<TEvent>& FrameEventQueue<TEvent>::get_events(uint32_t frame_index) const
{
    return m_frame_events[frame_index];
}

} // namespace omega

#endif // FRAME_EVENT_QUEUE_TPP
