#ifndef OMEGA_GPU_MATERIAL_STORAGE_HPP
#define OMEGA_GPU_MATERIAL_STORAGE_HPP

#include <omega/material/gpu_material_traits.hpp>
#include <omega/graphics/resources/resource_set_cache.hpp>

#include <omega/material/material_system.hpp>
#include <omega/material/material_usage_system.hpp>
#include <omega/texture/gpu_texture_system.hpp>
#include <omega/texture/texture_view_handle.hpp>

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <array>

namespace orendergraph
{

class RenderGraph;

} // namespace orendergraph

namespace ogfx
{

class ImageView;
class Sampler;
class ResourceSetLayout;

} // namespace ogfx

namespace omega
{

using MaterialTextureResolver = std::function<const ogfx::ImageView*(TextureHandle)>;

class IGpuMaterialStorage
{
  public:
    virtual ~IGpuMaterialStorage() = default;

    virtual const ogfx::ResourceSetLayoutDesc& layout_desc() const = 0;

    virtual void initialize(orendergraph::RenderGraph& rg, const ogfx::ResourceSetLayout& layout, uint32_t frame_count) = 0;

    virtual void synchronize(uint32_t frame_index, const ogfx::Sampler* sampler) = 0;

    virtual void clear() = 0;
};

template <typename T> class GpuMaterialStorage : public IGpuMaterialStorage
{
  public:
    using Handle = MaterialHandle<T>;
    using Hash = MaterialHandleHash<T>;
    using Cache = ResourceSetCache<Handle, Hash>;

    using TextureArray = decltype(MaterialTraits<T>::textures(std::declval<const T&>()));
    using TextureViewArray = std::array<TextureViewHandle, std::tuple_size_v<TextureArray>>;

    GpuMaterialStorage(const MaterialSystem& materials, const MaterialUsageSystem& usage, GpuTextureSystem& textures,
                       TextureHandle missing_texture);

    ~GpuMaterialStorage() override;

    const ogfx::ResourceSetLayoutDesc& layout_desc() const override
    {
        return m_layout_desc;
    }

    void initialize(orendergraph::RenderGraph& rg, const ogfx::ResourceSetLayout& layout, uint32_t frame_count) override;

    void synchronize(uint32_t frame_index, const ogfx::Sampler* sampler) override;

    void clear() override;

    const ogfx::ResourceSet* resource_set(uint32_t frame_index, Handle handle) const;

    bool is_ready(uint32_t frame_index, Handle handle) const;

  private:
    struct MaterialEntry
    {
        TextureArray textures{};
        TextureViewArray views{};

        bool textures_acquired = false;
        bool resource_set_acquired = false;
        bool ready = false;
    };

    struct FrameResources
    {
        std::unique_ptr<Cache> resource_sets;

        std::unordered_map<Handle, MaterialEntry, Hash> materials;
        std::unordered_set<Handle, Hash> pending;

        std::optional<uint64_t> usage_revision;
    };

    const MaterialSystem& m_materials;
    const MaterialUsageSystem& m_usage;

    GpuTextureSystem& m_textures;
    TextureHandle m_missing_texture;

    ogfx::ResourceSetLayoutDesc m_layout_desc;

    std::vector<FrameResources> m_frames;

    void create_layout();

    TextureArray get_textures(const T& material) const;

    bool acquire_textures(const TextureArray& textures);
    void release_textures(const TextureArray& textures);

    void release_entry(FrameResources& frame, Handle handle, MaterialEntry& entry);

    void synchronize_active_materials(FrameResources& frame);

    bool acquire_views(MaterialEntry& entry);
    void release_views(MaterialEntry& entry);

    bool prepare_material(FrameResources& frame, Handle handle, MaterialEntry& entry, const ogfx::Sampler* sampler);

    void process_pending_materials(FrameResources& frame, const ogfx::Sampler* sampler);
};

} // namespace omega

#include <omega/material/gpu_material_storage.tpp>

#endif // OMEGA_GPU_MATERIAL_STORAGE_HPP