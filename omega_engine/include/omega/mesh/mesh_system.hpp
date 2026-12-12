#ifndef OMEGA_MESH_SYSTEM_HPP
#define OMEGA_MESH_SYSTEM_HPP

#include <omega/mesh/mesh_asset.hpp>
#include <omega/mesh/mesh_data.hpp>
#include <omega/mesh/mesh_handle.hpp>
#include <omega/mesh/mesh_page.hpp>
#include <omega/mesh/mesh_layout_group.hpp>
#include <omega/mesh/vertex_layout_registry.hpp>
#include <omega/mesh/mesh_system_desc.hpp>

namespace omega
{

class EventSystem;

class MeshSystem
{
  public:
    MeshSystem(EventSystem& events, const MeshSystemDesc& desc = {});

    bool create_mesh(const MeshAsset& asset, MeshHandle& out_handle);
    bool release_mesh(MeshHandle handle);

    MeshData* get(MeshHandle handle);
    const MeshData* get(MeshHandle handle) const;

    uint32_t mesh_count() const;
    uint32_t layout_group_count() const;

    const MeshLayoutGroup* layout_group(VertexLayoutId layout) const;
    const VertexLayout* vertex_layout(VertexLayoutId layout) const;

    template <typename TCallback> void for_each(TCallback&& callback) const;

  private:
    struct MeshSlot
    {
        uint32_t generation = 0;
        bool occupied = false;
        MeshData data;
    };

    MeshSystemDesc m_desc;

    VertexLayoutRegistry m_layout_registry;
    std::vector<MeshLayoutGroup> m_layout_groups;

    std::vector<MeshSlot> m_mesh_slots;
    std::vector<uint32_t> m_free_mesh_indices;

    uint32_t m_mesh_count = 0;

    // Events
    EventSystem& m_events;
};

template <typename TCallback>
void MeshSystem::for_each(TCallback&& callback) const
{
    for (const MeshSlot& slot : m_mesh_slots)
    {
        if (!slot.occupied)
            continue;

        callback(slot.data.handle, slot.data);
    }
}

} // namespace omega

#endif // OMEGA_MESH_SYSTEM_HPP