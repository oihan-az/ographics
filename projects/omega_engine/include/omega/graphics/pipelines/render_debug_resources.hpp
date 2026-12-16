#ifndef OMEGA_RENDER_DEBUG_RESOURCES_HPP
#define OMEGA_RENDER_DEBUG_RESOURCES_HPP

#include <any>
#include <typeindex>
#include <unordered_map>
#include <utility>

namespace omega
{

// Resources are borrowed from the current scene pipeline and its render graph
class RenderDebugResources
{
  public:
    template <typename T> void publish(T value)
    {
        m_resources.insert_or_assign(std::type_index(typeid(T)), std::any(std::move(value)));
    }

    template <typename T> const T* find() const
    {
        const auto it = m_resources.find(std::type_index(typeid(T)));
        return it == m_resources.end() ? nullptr : std::any_cast<T>(&it->second);
    }

  private:
    std::unordered_map<std::type_index, std::any> m_resources;
};

} // namespace omega

#endif // OMEGA_RENDER_DEBUG_RESOURCES_HPP
