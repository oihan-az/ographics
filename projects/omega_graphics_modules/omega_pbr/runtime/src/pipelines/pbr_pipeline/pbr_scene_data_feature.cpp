#include <omega_pbr/pipelines/pbr_pipeline/pbr_scene_data_feature.hpp>

#include <omega_pbr/pipelines/pbr_pipeline/pbr_gpu_scene.hpp>
#include <orenderer/render_feature_context.hpp>
#include <ogfx/device.hpp>
#include <ogfx/resource_set.hpp>
#include <ogfx/sampler.hpp>
#include <omega_graphics/gpu_scene/gpu_scene_batches.hpp>
#include <omega_pbr_surface/features/geometry/pbr_opaque_feature.hpp>

#include <algorithm>
#include <cstddef>
#include <stdexcept>

namespace omega
{

namespace
{

uint32_t texture_capacity(const ogfx::ResourceLimits& limits, const ogfx::ResourceSetLayoutDesc& scene)
{
    uint64_t reserved = PbrOpaqueRenderFeature::gbuffer_target_count;
    for (const auto& binding : scene.bindings)
    {
        if (ogfx::has_flag(binding.stages, ogfx::ShaderStageFlags::Fragment))
            reserved += binding.array_count;
    }

    if (reserved >= limits.max_per_stage_resources)
        return 0;

    const auto remaining = limits.max_per_stage_resources - static_cast<uint32_t>(reserved);
    return std::min({limits.max_per_stage_sampled_images, limits.max_resource_set_sampled_images, remaining});
}

} // namespace

void PbrSceneDataFeature::build(orenderer::RenderFeatureContext& ctx)
{
    if (!m_frames.empty())
        throw std::logic_error("PBR scene data already built");

    if (m_frame_count == 0)
        throw std::invalid_argument("PBR scene data requires a frame slot");

    auto& graph = ctx.render_graph();

    const auto& limits = graph.device().resource_limits();
    const auto limit = limits.max_storage_buffer_range;

    if (limit < scene_command_stride)
        throw std::length_error("Storage buffer range cannot hold one scene command");

    ogfx::BufferDesc command_desc{};
    command_desc.size = scene_command_stride;
    command_desc.usage = ogfx::BufferUsage::Storage | ogfx::BufferUsage::Indirect;
    command_desc.memory_properties = ogfx::MemoryProperty::DeviceLocal;

    ogfx::BufferDesc camera_desc{};
    camera_desc.size = sizeof(GpuCamera);
    camera_desc.usage = ogfx::BufferUsage::Uniform;
    camera_desc.memory_properties = ogfx::MemoryProperty::HostVisible | ogfx::MemoryProperty::HostCoherent;

    using Stage = ogfx::ShaderStageFlags;
    using Type = ogfx::ResourceType;

    ogfx::ResourceSetLayoutDesc layout_desc{};
    layout_desc.bindings = {
        {Camera, Type::UniformBuffer, 1, Stage::Vertex | Stage::Fragment | Stage::Compute},
        {Geometries, Type::StorageBuffer, 1, Stage::Compute},
        {Instances, Type::StorageBuffer, 1, Stage::Vertex | Stage::Compute},
        {References, Type::StorageBuffer, 1, Stage::Fragment},
        {Opaque, Type::StorageBuffer, 1, Stage::Fragment},
        {Pbr, Type::StorageBuffer, 1, Stage::Fragment},
    };

    orendergraph::ResourceSetContext::Desc sets{};
    sets.resource_set_layouts_desc.push_back(layout_desc);
    sets.resource_sets_desc.resize(m_frame_count, orendergraph::ResourceSetDesc{0});

    using Flags = ogfx::ResourceBindingFlags;
    ogfx::ResourceSetLayoutDesc textures{};
    textures.bindings = {
        {PbrGpuScene::MaterialSampler, Type::Sampler, 1, Stage::Fragment},
        {PbrGpuScene::MaterialImages, Type::SampledTexture, 1, Stage::Fragment,
         Flags::PartiallyBound | Flags::VariableDescriptorCount},
    };

    // Probe with one image so the driver can report the actual layout maximum
    const auto layout_limit = ogfx::ResourceSetLayout::max_variable_descriptor_count(graph.device(), textures);
    const auto capacity = std::min(texture_capacity(limits, layout_desc), layout_limit);
    if (capacity == 0)
        throw std::runtime_error("PBR requires a supported variable-count material texture layout");

    textures.bindings[PbrGpuScene::MaterialImages].array_count = capacity;

    orendergraph::ResourceSetContext::Desc texture_sets{};
    texture_sets.resource_set_layouts_desc.push_back(textures);
    // OGFX interprets a zero variable count as the full layout maximum
    texture_sets.resource_sets_desc.resize(m_frame_count, orendergraph::ResourceSetDesc{0, 1});

    std::vector<FrameResources> frames(m_frame_count);

    try
    {
        for (auto& frame : frames)
        {
            if (!frame.camera.create(graph, camera_desc) || !frame.geometries.create(graph, limit) ||
                !frame.instances.create(graph, limit) || !frame.references.create(graph, limit) ||
                !frame.opaque.create(graph, limit) || !frame.pbr.create(graph, limit) ||
                !frame.command_instances.create(graph, limit) || !frame.indirect_commands.create(graph, command_desc))
            {
                throw std::runtime_error("Failed to create PBR scene buffers");
            }
        }

        m_sets.create(graph, sets);
        m_texture_sets.create(graph, texture_sets);
        m_material_sampler = graph.create_resource<ogfx::Sampler>(ogfx::SamplerDesc{});
        if (!m_material_sampler.is_valid())
            throw std::runtime_error("Failed to create the bindless material sampler");
    }
    catch (...)
    {
        m_texture_sets.release(graph);
        m_sets.release(graph);

        for (auto& frame : frames)
        {
            frame.camera.release(graph);
            frame.geometries.release(graph);
            frame.instances.release(graph);
            frame.command_instances.release(graph);
            frame.indirect_commands.release(graph);
            frame.references.release(graph);
            frame.opaque.release(graph);
            frame.pbr.release(graph);
        }

        throw;
    }

    m_texture_budget.capacity = capacity;
    m_frames.swap(frames);
    m_graph = &graph;
}

void PbrSceneDataFeature::declare_reads(orendergraph::IRenderGraphNode& geometry,
                                        orendergraph::IRenderGraphNode& lighting,
                                        orendergraph::IRenderGraphNode& shadows) const
{
    if (!m_graph)
        throw std::logic_error("PBR scene data has not been built");

    using Access = ogfx::AccessFlags;
    using Stage = ogfx::PipelineStage;

    for (uint32_t slot = 0; slot < m_frame_count; ++slot)
    {
        const auto& frame = m_frames[slot];
        const auto read = [slot](orendergraph::IRenderGraphNode& node, const auto& buffer, Access access, Stage stage)
        {
            node.read(buffer.get_handle(), {access, stage}).read_frame_slot = slot;
        };

        // Both raster passes resolve the instance and the common alpha-mask data
        for (auto* node : {&geometry, &shadows})
        {
            read(*node, frame.instances, Access::ShaderRead, Stage::VertexShader);
            read(*node, frame.references, Access::ShaderRead, Stage::FragmentShader);
            read(*node, frame.opaque, Access::ShaderRead, Stage::FragmentShader);
        }

        read(geometry, frame.camera, Access::UniformRead, Stage::VertexShader);
        read(geometry, frame.pbr, Access::ShaderRead, Stage::FragmentShader);
        read(lighting, frame.camera, Access::UniformRead, Stage::ComputeShader);
    }
}

void PbrSceneDataFeature::upload(uint32_t slot, const PbrGpuScene& scene, const GpuCamera& camera)
{
    if (!m_graph)
        throw std::logic_error("PBR scene data has not been built");

    auto& resources = m_frames.at(slot);
    const auto count = scene.command_instances.size();
    const auto limit = m_graph->device().resource_limits().max_storage_buffer_range;
    if (count > limit / scene_command_stride)
        throw std::length_error("Indirect commands exceed the storage buffer range");

    // Compute writes the active prefix. An empty frame retains the allocation
    const uint64_t bytes = uint64_t(count) * scene_command_stride;
    if (bytes != 0 && !resources.indirect_commands.ensure_capacity(*m_graph, bytes))
        throw std::runtime_error("Failed to grow the indirect command buffer");

    ensure_texture_capacity(slot, scene.textures.size());

    ogfx::BufferWriteInfo write{};
    write.data = &camera;
    write.size = sizeof(GpuCamera);
    const auto handle = resources.camera.get_handle();
    m_graph->get_resource(handle)->write(write);
    m_graph->mark_resource_modified(handle);

    resources.geometries.upload(*m_graph, scene.geometries.records());

    resources.instances.upload(*m_graph, scene.instances.records());
    resources.command_instances.upload(*m_graph, scene.command_instances);

    resources.references.upload(*m_graph, scene.references.records());

    resources.opaque.upload(*m_graph, scene.opaque.records());

    resources.pbr.upload(*m_graph, scene.pbr.records());

    update_descriptors(slot);

    const ogfx::SamplerBinding sampler{PbrGpuScene::MaterialSampler, 0, m_graph->get_resource(m_material_sampler)};
    scene.textures.write_changes(*texture_set(slot), resources.texture_bindings, sampler);

    m_texture_budget.required = scene.textures.size();
    m_texture_budget.peak = std::max(m_texture_budget.peak, m_texture_budget.required);
}

void PbrSceneDataFeature::ensure_texture_capacity(uint32_t slot, uint32_t required)
{
    const auto limit = m_texture_budget.capacity;
    if (required > limit)
        throw std::length_error("PBR material texture count exceeds the layout capacity");

    auto count = texture_set(slot)->variable_descriptor_count();
    if (count == 0)
        throw std::logic_error("PBR texture sets require an explicit allocation count");

    if (count >= required)
        return;

    while (count < required)
        count = count > limit / 2 ? limit : count * 2;

    m_texture_sets.replace_resource_set(*m_graph, {0, count}, slot);
    m_frames.at(slot).texture_bindings.reset();
}

void PbrSceneDataFeature::update_descriptors(uint32_t slot)
{
    auto& frame = m_frames.at(slot);
    auto revisions = frame.bound_revisions;

    orendergraph::ResourceWriteDesc write{};
    write.resource_set_idx = slot;
    auto& buffers = write.write_info.buffers;

    // The camera allocation stays fixed for the lifetime of this slot
    if (revisions[Camera] == 0)
    {
        buffers.push_back({Camera, 0, frame.camera.get_handle(), 0, sizeof(GpuCamera)});
        revisions[Camera] = 1;
    }

    const auto append = [&](Binding binding, const auto& table)
    {
        const auto revision = table.binding_revision();
        if (revisions[binding] == revision)
            return;

        buffers.push_back({binding, 0, table.get_handle(), 0, static_cast<std::size_t>(table.descriptor_range())});
        revisions[binding] = revision;
    };

    append(Geometries, frame.geometries);
    append(Instances, frame.instances);
    append(References, frame.references);
    append(Opaque, frame.opaque);
    append(Pbr, frame.pbr);

    if (buffers.empty())
        return;

    m_sets.update_resource_set(*m_graph, write);
    frame.bound_revisions = revisions;
}

} // namespace omega
