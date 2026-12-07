
#include <orendergraph/node_context/ray_tracing_context.hpp>

#include <orendergraph/render_graph_core.hpp>

#include <stdexcept>

namespace orendergraph
{

void RayTracingContext::create(RenderGraph& graph, const Desc& desc)
{
    // Release dependent objects before recreating the pipeline layout
    release_sbt_buffer(graph);
    release_pipeline(graph);
    release_shaders(graph);

    PipelineContext::create(graph, desc);

    create_shaders(graph, desc);
    create_pipeline(graph, desc);
    create_sbt_buffer(graph);
}

void RayTracingContext::create_shaders(RenderGraph& graph, const Desc& desc)
{
    // Preserve shader group indices
    // An empty miss shader descriptor
    // must not silently shift subsequent miss shader indices
    for (const ogfx::ShaderDesc& shader_desc : desc.miss_shader_descs)
    {
        if (shader_desc.bytecode.empty())
            throw std::invalid_argument("Empty ray tracing miss shader");
    }

    release_sbt_buffer(graph);
    release_pipeline(graph);
    release_shaders(graph);

    if (desc.raygen_shader_desc.bytecode.empty())
        return;

    // Ray generation shader
    raygen_shader = graph.get_or_create_object<ogfx::Shader>(desc.raygen_shader_desc);

    // Miss shaders
    miss_shaders.reserve(desc.miss_shader_descs.size());
    for (const ogfx::ShaderDesc& shader_desc : desc.miss_shader_descs)
        miss_shaders.push_back(graph.get_or_create_object<ogfx::Shader>(shader_desc));

    // Hit shader groups
    hit_shaders.reserve(desc.hit_shader_descs.size());
    for (const RayTracingHitShadersDesc& shader_desc : desc.hit_shader_descs)
    {
        ogfx::RayTracingHitShaders hit_group{};

        hit_group.closest_hit_shader = shader_desc.closest_hit_shader_desc.bytecode.empty()
                                       ? nullptr
                                       : graph.get_or_create_object<ogfx::Shader>(shader_desc.closest_hit_shader_desc);

        hit_group.any_hit_shader = shader_desc.any_hit_shader_desc.bytecode.empty()
                                   ? nullptr
                                   : graph.get_or_create_object<ogfx::Shader>(shader_desc.any_hit_shader_desc);

        hit_group.intersection_shader = shader_desc.intersection_shader_desc.bytecode.empty()
                                        ? nullptr
                                        : graph.get_or_create_object<ogfx::Shader>(shader_desc.intersection_shader_desc);

        hit_shaders.push_back(hit_group);
    }
}

void RayTracingContext::create_pipeline(RenderGraph& graph, const Desc& desc)
{
    // The previous SBT is no longer valid for the new pipeline
    release_sbt_buffer(graph);
    release_pipeline(graph);

    // No ray tracing pipeline can be created without a raygen shader
    if (!raygen_shader)
        return;

    ogfx::RayTracingPipelineDesc pipeline_desc{};

    pipeline_desc.layout = pipeline_layout;
    pipeline_desc.max_recursion_depth = desc.max_recursion_depth;

    pipeline_desc.raygen_shader = raygen_shader;
    pipeline_desc.miss_shaders = miss_shaders;
    pipeline_desc.hit_shaders = hit_shaders;

    pipeline = graph.get_or_create_object<ogfx::RayTracingPipeline>(pipeline_desc);
}

void RayTracingContext::create_sbt_buffer(RenderGraph& graph)
{
    release_sbt_buffer(graph);

    if (!pipeline)
        return;

    const uint32_t group_count = pipeline->group_count();

    ogfx::BufferDesc sbt_desc{};

    sbt_desc.size = pipeline->sbt_size(group_count);

    sbt_desc.usage = ogfx::BufferUsage::ShaderBindingTable | ogfx::BufferUsage::ShaderDeviceAddress;

    sbt_desc.memory_properties = ogfx::MemoryProperty::HostVisible | ogfx::MemoryProperty::HostCoherent;

    sbt_buffer_handle = graph.create_resource<ogfx::Buffer>(sbt_desc);
    sbt_buffer = graph.get_resource(sbt_buffer_handle);

    pipeline->write_handles_to_buffer(0, group_count, *sbt_buffer);
}

void RayTracingContext::release_shaders(RenderGraph& graph)
{
    if (raygen_shader)
        graph.release_object(raygen_shader);

    raygen_shader = nullptr;

    for (const ogfx::Shader* shader : miss_shaders)
    {
        if (shader)
            graph.release_object(shader);
    }

    miss_shaders.clear();

    for (ogfx::RayTracingHitShaders& hit_group : hit_shaders)
    {
        if (hit_group.closest_hit_shader)
            graph.release_object(hit_group.closest_hit_shader);

        if (hit_group.any_hit_shader)
            graph.release_object(hit_group.any_hit_shader);

        if (hit_group.intersection_shader)
            graph.release_object(hit_group.intersection_shader);
    }

    hit_shaders.clear();
}

void RayTracingContext::release_pipeline(RenderGraph& graph)
{
    if (pipeline)
        graph.release_object(pipeline);

    pipeline = nullptr;
}

void RayTracingContext::release_sbt_buffer(RenderGraph& graph)
{
    if (sbt_buffer)
        graph.release_resource<ogfx::Buffer>(sbt_buffer_handle);

    sbt_buffer = nullptr;
    sbt_buffer_handle = {};
}

} // namespace orendergraph