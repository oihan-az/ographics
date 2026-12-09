#ifndef OMEGA_MATERIAL_SYSTEM_HPP
#define OMEGA_MATERIAL_SYSTEM_HPP

#include <omega/material/material_pool.hpp>
#include <omega/material/material_event.hpp>
#include <omega/core/event/event_system.hpp>

#include <memory>
#include <typeindex>
#include <unordered_map>
#include <cstdint>

namespace omega
{

class MaterialSystem
{
  public:
    MaterialSystem(EventSystem& events);

    template <typename T> MaterialHandle<T> create(T material);
    template <typename T> bool destroy(MaterialHandle<T> handle);

    template <typename T> T* get(MaterialHandle<T> handle);
    template <typename T> const T* get(MaterialHandle<T> handle) const;

    template <typename T> bool has(MaterialHandle<T> handle) const;

    template <typename T> bool mark_dirty(MaterialHandle<T> handle);

    uint64_t revision() const { return m_revision; }

    template <typename T, typename TFunction> void for_each(TFunction&& function) const;

  private:
    template <typename T> MaterialPool<T>& get_or_create_pool();
    template <typename T> MaterialPool<T>* find_pool();
    template <typename T> const MaterialPool<T>* find_pool() const;

    uint64_t m_revision = 0;

    std::unordered_map<std::type_index, std::unique_ptr<IMaterialPool>> m_pools;

    EventSystem& m_events;
};

} // namespace omega

#include <omega/material/material_system.tpp>

#endif // OMEGA_MATERIAL_SYSTEM_HPP