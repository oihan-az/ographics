#ifndef OMEGA_MATERIAL_DATA_FEATURE_HPP
#define OMEGA_MATERIAL_DATA_FEATURE_HPP

#include <omega/material/gpu_material_storage.hpp>

#include <orenderer/render_feature.hpp>
#include <orendergraph/resource_handle.hpp>

#include <omega/texture/texture_view_handle.hpp>

#include <any>
#include <functional>
#include <memory>
#include <typeindex>
#include <unordered_map>
#include <vector>

namespace omega
{

class GraphicsSystem;
class MaterialUsageSystem;

struct MaterialDataFeatureDesc
{
    GraphicsSystem& graphics;
};

class MaterialDataFeature : public orenderer::IRenderFeature
{
  public:
    MaterialDataFeature(const MaterialDataFeatureDesc& desc);
    ~MaterialDataFeature() override;

    void build(orenderer::RenderFeatureContext& ctx) override;

    template <typename T> void register_material();

    template <typename T>
    const ogfx::ResourceSetLayoutDesc& resource_set_layout_desc() const;

    template <typename T>
    const ogfx::ResourceSet* resource_set(uint32_t frame_index, MaterialHandle<T> handle) const;

    template <typename T>
    bool is_ready(uint32_t frame_index, MaterialHandle<T> handle) const;

    template <typename T>
    MaterialHandle<T> create_default_material(T material);

    template <typename T>
    MaterialHandle<T> default_material() const;

    orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>* node() const
    {
        return m_node;
    }

  private:
    struct RegisteredMaterial
    {
        std::unique_ptr<IGpuMaterialStorage> storage;

        uint32_t layout_index = 0;

        std::any default_material;
    };

    MaterialDataFeatureDesc m_desc;

    std::unordered_map<std::type_index, RegisteredMaterial> m_storages;

    std::vector<std::function<void()>> m_default_material_cleanup;

    orendergraph::ResourceHandle<ogfx::Sampler> m_sampler;

    orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>* m_node = nullptr;

    template <typename T> const GpuMaterialStorage<T>* find_storage() const;

    void create_resources(orendergraph::RenderGraph& rg);
    void add_node(orendergraph::RenderGraph& rg);

    void synchronize(orendergraph::RenderGraph& rg);

    void release_resources();
};

template <typename... TMaterials>
class TypedMaterialDataFeature : public MaterialDataFeature
{
  public:
    TypedMaterialDataFeature(const MaterialDataFeatureDesc& desc)
        : MaterialDataFeature(desc)
    {
        (register_material<TMaterials>(), ...);
    }
};

} // namespace omega

#include <omega/graphics/pipelines/raster_pipeline/features/material_data_feature.tpp>

#endif // OMEGA_MATERIAL_DATA_FEATURE_HPP