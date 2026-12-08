#include <omega/graphics/pipelines/raster_pipeline/features/material_data_feature.hpp>

#include <orenderer/render_feature_context.hpp>
#include <orendergraph/render_graph.hpp>

#include <ogfx/image.hpp>
#include <ogfx/image_view.hpp>
#include <ogfx/sampler.hpp>

#include <omega/core/component/component_system.hpp>
#include <omega/graphics/graphics_system.hpp>
#include <omega/material/material_system.hpp>
#include <omega/renderable/opaque_renderable.hpp>
#include <omega/renderable/pbr_opaque_renderable.hpp>
#include <omega/shadows/shadow_caster.hpp>
#include <omega/texture/gpu_texture_system.hpp>

#include <array>
#include <cassert>
#include <type_traits>
#include <utility>

namespace omega
{
namespace
{

ogfx::ResourceBindingDesc resource_binding(uint32_t binding, ogfx::ResourceType type)
{
    ogfx::ResourceBindingDesc result{};
    result.binding = binding;
    result.type = type;
    result.stages = ogfx::ShaderStageFlags::Fragment;

    return result;
}

template <typename TCache, typename THandle>
bool update_resource_set(TCache& cache, THandle handle, const ogfx::ResourceSetWriteInfo& writes)
{
    if constexpr (std::is_void_v<decltype(cache.update(handle, writes))>)
    {
        cache.update(handle, writes);
        return true;
    }
    else
    {
        return cache.update(handle, writes);
    }
}

template <typename TResources, typename THandles, typename TWriter>
void synchronize_material_sets(TResources& resources, const THandles& required, TWriter&& writer)
{
    auto& cache = *resources.sets;

    resources.ready.clear();

    // Release materials no longer required by this frame
    for (auto it = resources.active.begin(); it != resources.active.end();)
    {
        if (required.contains(*it))
        {
            ++it;
            continue;
        }

        cache.release(*it);
        it = resources.active.erase(it);
    }

    // Acquire new materials and update their descriptors
    for (const auto& handle : required)
    {
        if (!resources.active.contains(handle))
        {
            if (!cache.acquire(handle))
                continue;

            resources.active.insert(handle);
        }

        ogfx::ResourceSetWriteInfo writes{};

        if (!writer(handle, writes))
            continue;

        if (update_resource_set(cache, handle, writes))
            resources.ready.insert(handle);
    }
}

} // namespace

MaterialDataFeature::MaterialDataFeature(const MaterialDataFeatureDesc& desc) : m_desc(desc)
{
    create_resource_layouts();
}

void MaterialDataFeature::create_resource_layouts()
{
    m_opaque_layout_desc.bindings = {resource_binding(0, ogfx::ResourceType::SampledTexture),
                                     resource_binding(1, ogfx::ResourceType::Sampler)};

    for (uint32_t binding = 0; binding < 4; ++binding)
    {
        m_pbr_layout_desc.bindings.push_back(resource_binding(binding, ogfx::ResourceType::SampledTexture));
    }
}

void MaterialDataFeature::create_resources(orendergraph::RenderGraph& rg)
{
    m_sampler = rg.create_resource<ogfx::Sampler>(ogfx::SamplerDesc{});

    auto& materials = m_desc.graphics.materials();

    m_default_opaque = materials.create(OpaqueMaterial{});

    PbrOpaqueMaterial pbr{};
    pbr.opaque_material = m_default_opaque;

    m_default_pbr = materials.create(pbr);
}

void MaterialDataFeature::build(orenderer::RenderFeatureContext& ctx)
{
    auto& rg = ctx.render_graph();

    create_resources(rg);
    add_node(rg);
    create_frame_resources(rg);
}

void MaterialDataFeature::create_frame_resources(orendergraph::RenderGraph& rg)
{
    m_frame_resources.resize(m_desc.graphics.max_frames_in_flight());

    auto& context = m_node->context();

    for (FrameResources& frame : m_frame_resources)
    {
        frame.opaque.sets = std::make_unique<ResourceSetCache<OpaqueHandle, MaterialHandleHash<OpaqueMaterial>>>(
            rg.device(), rg.get_resource_allocator(), *context.resource_set_layouts[0]);

        frame.pbr.sets = std::make_unique<ResourceSetCache<PbrHandle, MaterialHandleHash<PbrOpaqueMaterial>>>(
            rg.device(), rg.get_resource_allocator(), *context.resource_set_layouts[1]);
    }
}

void MaterialDataFeature::add_node(orendergraph::RenderGraph& rg)
{
    m_node = rg.add_node<orendergraph::ResourceSetContext>(
        "Material Data",
        [this](orendergraph::RenderGraph&, orendergraph::ResourceSetContext::Desc& desc)
        {
            desc.resource_set_layouts_desc.push_back(m_opaque_layout_desc);
            desc.resource_set_layouts_desc.push_back(m_pbr_layout_desc);
        });

    m_node->set_pre_execute(
        [this](orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd,
               orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>& node)
        {
            FrameResources& frame = m_frame_resources[m_desc.graphics.current_frame()];

            update_materials(rg, frame);

            orendergraph::NodePreExecute<orendergraph::ResourceSetContext>::execute(rg, cmd, node);
        });
}

const ogfx::ImageView* MaterialDataFeature::resolve_texture(TextureHandle texture)
{
    auto& textures = m_desc.graphics.gpu_textures();

    if (!texture.is_valid())
        texture = m_desc.graphics.missing_texture();

    if (!textures.is_resident(texture))
    {
        if (!textures.is_pending(texture) && !textures.is_uploading(texture))
            textures.make_resident(texture);

        return nullptr;
    }

    if (texture == m_desc.graphics.missing_texture())
        return textures.get_view(m_desc.graphics.missing_texture_view());

    auto it = m_texture_views.find(texture);

    if (it != m_texture_views.end())
    {
        if (textures.is_view_valid(it->second))
        {
            if (const auto* view = textures.get_view(it->second))
                return view;
        }

        m_texture_views.erase(it);
    }

    const ogfx::Image* image = textures.get_image(texture);

    if (!image)
        return nullptr;

    TextureViewDesc desc{};
    desc.mip_level_count = image->mip_levels();

    const TextureViewHandle handle = textures.create_view(texture, desc);

    if (!handle.is_valid())
        return nullptr;

    m_texture_views.insert_or_assign(texture, handle);

    return textures.get_view(handle);
}

void MaterialDataFeature::update_materials(orendergraph::RenderGraph& rg, FrameResources& frame)
{
    auto& materials = m_desc.graphics.materials();

    std::unordered_set<OpaqueHandle, MaterialHandleHash<OpaqueMaterial>> required_opaque;
    std::unordered_set<PbrHandle, MaterialHandleHash<PbrOpaqueMaterial>> required_pbr;

    required_opaque.insert(m_default_opaque);
    required_pbr.insert(m_default_pbr);

    // Collect materials required by the PBR pass.
    for (Entity entity : m_desc.components.entities_with<PbrOpaqueRenderable>())
    {
        const auto* renderable = m_desc.components.get<PbrOpaqueRenderable>(entity);

        if (!renderable)
            continue;

        const auto* material = materials.get(renderable->material);

        if (!material || !materials.has(material->opaque_material))
            continue;

        required_pbr.insert(renderable->material);
        required_opaque.insert(material->opaque_material);
    }

    // Collect common opaque materials required by shadow generation.
    for (Entity entity : m_desc.components.entities_with<ShadowCaster>())
    {
        for (const OpaqueRenderable* renderable :
             m_desc.components.get_derived<OpaqueRenderable>(entity))
        {
            if (!renderable)
                continue;

            const OpaqueHandle handle = renderable->opaque_material(materials);

            if (materials.has(handle))
                required_opaque.insert(handle);
        }
    }

    // Opaque material sets
    synchronize_material_sets(frame.opaque, required_opaque,
        [&](OpaqueHandle handle, ogfx::ResourceSetWriteInfo& writes)
        {
            const OpaqueMaterial* material = materials.get(handle);

            if (!material)
                return false;

            const ogfx::ImageView* view = resolve_texture(material->base_color_texture);

            if (!view)
                return false;

            ogfx::ImageBinding image{};
            image.binding = 0;
            image.image_state = ogfx::ImageState::ShaderRead;
            image.image_view = view;

            writes.textures.push_back(image);

            auto& sampler = writes.samplers.emplace_back();
            sampler.binding = 1;
            sampler.sampler = rg.get_resource(m_sampler);

            return sampler.sampler != nullptr;
        }
    );

    // PBR-specific material sets
    synchronize_material_sets(frame.pbr, required_pbr,
        [&](PbrHandle handle, ogfx::ResourceSetWriteInfo& writes)
        {
            const PbrOpaqueMaterial* material = materials.get(handle);

            if (!material)
                return false;

            const std::array<TextureHandle, 4> textures =
            {
                material->metallic_roughness_texture,
                material->normal_texture,
                material->occlusion_texture,
                material->emissive_texture
            };

            bool all_ready = true;

            for (uint32_t binding = 0; binding < textures.size(); ++binding)
            {
                const ogfx::ImageView* view = resolve_texture(textures[binding]);

                if (!view)
                {
                    all_ready = false;
                    continue;
                }

                ogfx::ImageBinding image{};
                image.binding = binding;
                image.image_state = ogfx::ImageState::ShaderRead;
                image.image_view = view;

                writes.textures.push_back(image);
            }

            return all_ready;
        }
    );
}

const ogfx::ResourceSet* MaterialDataFeature::opaque_set(uint32_t frame_index, OpaqueHandle handle) const
{
    assert(frame_index < m_frame_resources.size());

    const auto& resources = m_frame_resources[frame_index].opaque;

    if (!resources.ready.contains(handle))
        return nullptr;

    return resources.sets->get(handle);
}

const ogfx::ResourceSet* MaterialDataFeature::pbr_set(uint32_t frame_index, PbrHandle handle) const
{
    assert(frame_index < m_frame_resources.size());

    const auto& resources = m_frame_resources[frame_index].pbr;

    if (!resources.ready.contains(handle))
        return nullptr;

    return resources.sets->get(handle);
}

} // namespace omega