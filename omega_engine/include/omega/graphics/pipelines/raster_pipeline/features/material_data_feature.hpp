#ifndef OMEGA_MATERIAL_DATA_FEATURE_HPP
#define OMEGA_MATERIAL_DATA_FEATURE_HPP

#include <orenderer/render_feature.hpp>
#include <orendergraph/node_context/resource_set_context.hpp>
#include <orendergraph/resource_handle.hpp>

#include <omega/graphics/resources/resource_set_cache.hpp>
#include <omega/material/material_handle.hpp>
#include <omega/material/materials/opaque_material.hpp>
#include <omega/material/materials/pbr_opaque_material.hpp>
#include <omega/texture/texture_handle.hpp>
#include <omega/texture/texture_view_handle.hpp>

#include <cstdint>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace ogfx
{
class Sampler;
class ImageView;
class ResourceSet;
} // namespace ogfx

namespace orendergraph
{
class RenderGraph;
template <typename TContext> class RenderGraphNode;
} // namespace orendergraph

namespace omega
{

class ComponentSystem;
class GraphicsSystem;

struct MaterialDataFeatureDesc
{
    ComponentSystem& components;
    GraphicsSystem& graphics;
};

class MaterialDataFeature : public orenderer::IRenderFeature
{
  public:
    using OpaqueHandle = MaterialHandle<OpaqueMaterial>;
    using PbrHandle = MaterialHandle<PbrOpaqueMaterial>;

    MaterialDataFeature(const MaterialDataFeatureDesc& desc);

    void build(orenderer::RenderFeatureContext& ctx) override;

    orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>* node() const
    {
        return m_node;
    }

    const ogfx::ResourceSetLayoutDesc& opaque_layout_desc() const
    {
        return m_opaque_layout_desc;
    }

    const ogfx::ResourceSetLayoutDesc& pbr_layout_desc() const
    {
        return m_pbr_layout_desc;
    }

    const ogfx::ResourceSet* opaque_set(uint32_t frame_index, OpaqueHandle handle) const;
    const ogfx::ResourceSet* pbr_set(uint32_t frame_index, PbrHandle handle) const;

    OpaqueHandle default_opaque_material() const
    {
        return m_default_opaque;
    }
    PbrHandle default_pbr_material() const
    {
        return m_default_pbr;
    }

  private:
    template <typename T> struct MaterialResources
    {
        using Handle = MaterialHandle<T>;
        using Hash = MaterialHandleHash<T>;

        std::unique_ptr<ResourceSetCache<Handle, Hash>> sets;

        std::unordered_set<Handle, Hash> active;
        std::unordered_set<Handle, Hash> ready;
    };

    struct FrameResources
    {
        MaterialResources<OpaqueMaterial> opaque;
        MaterialResources<PbrOpaqueMaterial> pbr;
    };

    MaterialDataFeatureDesc m_desc;

    OpaqueHandle m_default_opaque{};
    PbrHandle m_default_pbr{};

    std::vector<FrameResources> m_frame_resources;

    std::unordered_map<TextureHandle, TextureViewHandle, TextureHandleHash> m_texture_views;

    orendergraph::ResourceHandle<ogfx::Sampler> m_sampler;

    ogfx::ResourceSetLayoutDesc m_opaque_layout_desc;
    ogfx::ResourceSetLayoutDesc m_pbr_layout_desc;

    orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>* m_node = nullptr;

    void create_resource_layouts();
    void create_resources(orendergraph::RenderGraph& rg);
    void create_frame_resources(orendergraph::RenderGraph& rg);
    void add_node(orendergraph::RenderGraph& rg);

    void update_materials(orendergraph::RenderGraph& rg, FrameResources& frame);

    const ogfx::ImageView* resolve_texture(TextureHandle texture);
};

} // namespace omega

#endif // OMEGA_MATERIAL_DATA_FEATURE_HPP