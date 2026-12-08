#include <omega/graphics/graphics_system.hpp>
#include <omega/graphics/pipelines/raster_pipeline/features/material_data_feature.hpp>

#include <ogfx/sampler.hpp>

namespace omega
{

MaterialDataFeature::MaterialDataFeature(const MaterialDataFeatureDesc& desc) : m_desc(desc) {}

MaterialDataFeature::~MaterialDataFeature()
{
    release_resources();
}

void MaterialDataFeature::build(orenderer::RenderFeatureContext& ctx)
{
    auto& rg = ctx.render_graph();

    create_resources(rg);
    add_node(rg);
}

void MaterialDataFeature::create_resources(orendergraph::RenderGraph& rg)
{
    m_sampler = rg.create_resource<ogfx::Sampler>(ogfx::SamplerDesc{});
}

void MaterialDataFeature::add_node(orendergraph::RenderGraph& rg)
{
    m_node = rg.add_node<orendergraph::ResourceSetContext>(
        "Material Data",
        [this](orendergraph::RenderGraph&, orendergraph::ResourceSetContext::Desc& desc)
        {
            desc.resource_set_layouts_desc.resize(m_storages.size());

            for (const auto& [type, material] : m_storages)
            {
                desc.resource_set_layouts_desc[material.layout_index] = material.storage->layout_desc();
            }
        });

    auto& context = m_node->context();

    for (auto& [type, material] : m_storages)
    {
        material.storage->initialize(rg, *context.resource_set_layouts[material.layout_index],
                                     m_desc.graphics.max_frames_in_flight());
    }

    m_node->set_pre_execute(
        [this](orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd,
               orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>& node)
        {
            synchronize(rg);

            orendergraph::NodePreExecute<orendergraph::ResourceSetContext>::execute(rg, cmd, node);
        });
}

void MaterialDataFeature::synchronize(orendergraph::RenderGraph& rg)
{
    const uint32_t frame_index = m_desc.graphics.current_frame();

    const auto* sampler = rg.get_resource(m_sampler);

    for (auto& [type, material] : m_storages)
        material.storage->synchronize(frame_index, sampler);
}

void MaterialDataFeature::release_resources()
{
    for (auto& [type, material] : m_storages)
        material.storage->clear();

    for (auto it = m_default_material_cleanup.rbegin(); it != m_default_material_cleanup.rend(); ++it)
    {
        (*it)();
    }

    m_default_material_cleanup.clear();
    m_storages.clear();
}

} // namespace omega