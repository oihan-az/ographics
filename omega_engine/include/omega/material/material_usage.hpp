#ifndef OMEGA_MATERIAL_USAGE_HPP
#define OMEGA_MATERIAL_USAGE_HPP

#include <omega/material/material_handle.hpp>

#include <cstdint>
#include <memory>
#include <typeindex>
#include <unordered_map>
#include <unordered_set>

namespace omega
{

class MaterialSystem;

class MaterialUsage
{
  public:
    virtual ~MaterialUsage() = default;

    template <typename T> void retain_root(MaterialHandle<T> handle);

    template <typename T> bool release_root(MaterialHandle<T> handle);

    template <typename T> uint32_t root_reference_count(MaterialHandle<T> handle) const;

    template <typename T> using RootReferences = std::unordered_map<MaterialHandle<T>, uint32_t, MaterialHandleHash<T>>;

    template <typename T> const RootReferences<T>& root_references() const;

    uint64_t root_revision() const
    {
        return m_root_revision;
    }

    template <typename T> using ActiveMaterials = std::unordered_set<MaterialHandle<T>, MaterialHandleHash<T>>;

    template <typename T> const ActiveMaterials<T>& active_materials() const;

    template <typename T> bool is_active(MaterialHandle<T> handle) const;

    uint64_t active_revision() const
    {
        return m_active_revision;
    }

    void update(const MaterialSystem& materials);

  private:
    struct IMaterialUsageStorage
    {
        virtual ~IMaterialUsageStorage() = default;

        virtual void clear_active() = 0;

        virtual void visit_roots(MaterialUsage& usage, const MaterialSystem& materials) const = 0;
    };

    template <typename T> struct MaterialUsageStorage : public IMaterialUsageStorage
    {
        RootReferences<T> references;
        ActiveMaterials<T> active;

        void clear_active() override
        {
            active.clear();
        }

        void visit_roots(MaterialUsage& usage, const MaterialSystem& materials) const override;
    };

    template <typename T> MaterialUsageStorage<T>& get_or_create_storage();

    template <typename T> const MaterialUsageStorage<T>* find_storage() const;

    template <typename T> void visit_material(MaterialHandle<T> handle, const MaterialSystem& materials);

    std::unordered_map<std::type_index, std::unique_ptr<IMaterialUsageStorage>> m_storages;

    uint64_t m_root_revision = 0;
    uint64_t m_last_root_revision = 0;
    uint64_t m_last_material_revision = 0;
    uint64_t m_active_revision = 0;

    void rebuild_active_materials(const MaterialSystem& materials);
};

} // namespace omega

#include <omega/material/material_usage.tpp>

#endif // OMEGA_MATERIAL_USAGE_HPP