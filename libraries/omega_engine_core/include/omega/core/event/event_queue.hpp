#ifndef OMEGA_EVENT_QUEUE_HPP
#define OMEGA_EVENT_QUEUE_HPP

#include <cstdint>
#include <vector>

namespace omega
{

class IEventQueue
{
  public:
    virtual ~IEventQueue() = default;
    virtual void swap_buffers() = 0;
};

template <typename TEvent> class EventQueue : public IEventQueue
{
  public:
    void swap_buffers() override;

    void push(TEvent&& event);
    void push_current(TEvent&& event);
    const std::vector<TEvent>& get_events() const;

  private:
    std::vector<TEvent> m_buffer_incoming;
    std::vector<TEvent> m_buffer_processing;
};

} // namespace omega

#include "event_queue.tpp"

#endif // OMEGA_EVENT_QUEUE_HPP
