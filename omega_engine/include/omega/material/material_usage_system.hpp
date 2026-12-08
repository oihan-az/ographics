#ifndef OMEGA_MATERIAL_USAGE_SYSTEM_HPP
#define OMEGA_MATERIAL_USAGE_SYSTEM_HPP

#include <omega/material/material_handle.hpp>

#include <cstdint>
#include <functional>
#include <memory>
#include <typeindex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace omega
{

class ComponentSystem;
class EventSystem;
class MaterialSystem;

class MaterialUsageSystem
{
  public:
    MaterialUsageSystem(ComponentSystem& components, EventSystem& events);

    template <typename T> void register_renderable();

    template <typename T> void retain_root(MaterialHandle<T> handle);
    template <typename T> bool release_root(MaterialHandle<T> handle);

    template <typename T> uint32_t root_reference_count(MaterialHandle<T> handle) const;

    template <typename T> using RootReferences = std::unordered_map<MaterialHandle<T>, uint32_t, MaterialHandleHash<T>>;

    template <typename T> const RootReferences<T>& root_references() const;

    uint64_t root_revision() const { return m_root_revision; }

    template <typename T> using ActiveMaterials = std::unordered_set<MaterialHandle<T>, MaterialHandleHash<T>>;

    template <typename T> const ActiveMaterials<T>& active_materials() const;

    template <typename T> bool is_active(MaterialHandle<T> handle) const;

    uint64_t active_revision() const { return m_active_revision; }

    void update(const MaterialSystem& materials);

  private:
    struct IMaterialUsageStorage
    {
        virtual ~IMaterialUsageStorage() = default;
        virtual void clear_active() = 0;
        virtual void visit_roots(MaterialUsageSystem& system, const MaterialSystem& materials) const = 0;
    };

    template <typename T> 
    struct MaterialUsageStorage : public IMaterialUsageStorage
    {
        RootReferences<T> references;
        ActiveMaterials<T> active;

        void clear_active() override { active.clear(); }

        void visit_roots(MaterialUsageSystem& system, const MaterialSystem& materials) const override;
    };

    template <typename T> MaterialUsageStorage<T>& get_or_create_storage();
    template <typename T> const MaterialUsageStorage<T>* find_storage() const;

    ComponentSystem& m_components;
    EventSystem& m_events;

    std::unordered_map<std::type_index, std::unique_ptr<IMaterialUsageStorage>> m_storages;

    std::unordered_set<std::type_index> m_registered_renderables;
    std::vector<std::function<void(MaterialUsageSystem&)>> m_trackers;

    uint64_t m_root_revision = 0;

    template <typename T> void visit_material(MaterialHandle<T> handle, const MaterialSystem& materials);

    void rebuild_active_materials(const MaterialSystem& materials);

    uint64_t m_last_root_revision = 0;
    uint64_t m_last_material_revision = 0;
    uint64_t m_active_revision = 0;
};

} // namespace omega

#include <omega/material/material_usage_system.tpp>

#endif // OMEGA_MATERIAL_USAGE_SYSTEM_HPP