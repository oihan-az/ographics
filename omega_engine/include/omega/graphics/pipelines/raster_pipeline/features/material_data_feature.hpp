#ifndef OMEGA_MATERIAL_DATA_FEATURE_HPP
#define OMEGA_MATERIAL_DATA_FEATURE_HPP

#include <omega/material/gpu_material_storage.hpp>
#include <omega/graphics/resources/material_data_provider.hpp>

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
    MaterialUsage& usage;
};

class MaterialDataFeature : public orenderer::IRenderFeature, public IMaterialDataProvider
{
  public:
    MaterialDataFeature(const MaterialDataFeatureDesc& desc);
    ~MaterialDataFeature() override;

    void build(orenderer::RenderFeatureContext& ctx) override;

    template <typename T> void register_material();

    template <typename T>
    MaterialHandle<T> create_default_material(T material);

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

        const ogfx::ResourceSetLayoutDesc* layout_desc = nullptr;

        std::function<const ogfx::ResourceSet*(uint32_t, uint32_t, uint32_t)> resource_set;

        std::function<bool(uint32_t, uint32_t, uint32_t)> is_ready;
    };

    MaterialDataFeatureDesc m_desc;

    std::unordered_map<std::type_index, RegisteredMaterial> m_storages;

    std::vector<std::function<void()>> m_default_material_cleanup;

    orendergraph::ResourceHandle<ogfx::Sampler> m_sampler;

    orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>* m_node = nullptr;

    void create_resources(orendergraph::RenderGraph& rg);
    void add_node(orendergraph::RenderGraph& rg);

    void synchronize(orendergraph::RenderGraph& rg);

    void release_resources();

    const RegisteredMaterial* find_registered(std::type_index type) const;

    const ogfx::ResourceSetLayoutDesc* find_resource_set_layout(std::type_index type) const override;

    const ogfx::ResourceSet* find_resource_set(std::type_index type, uint32_t frame_index, uint32_t index,
                                               uint32_t generation) const override;

    bool is_material_ready(std::type_index type, uint32_t frame_index, uint32_t index,
                           uint32_t generation) const override;

    const std::any* find_default_material(std::type_index type) const override;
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